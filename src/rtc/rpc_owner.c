#include "rpc_owner.h"
#include "rpc_native.h"
#include "packet_owner.h"
#include "../protocol/json.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdlib.h>

/* In the default mode the
 * methods and bounds are your firmware's local configuration and any caller of the one-call Room may call (the join tokens' grants are
 * the fence), or, with agent_callers_only, only an Agent in the Room. There is no Control policy, caller list, peer binding or in-call expiry. */
#define SLOTS 2U
#define REQUEST_IDS 64U /* the IDs remembered, whatever the configuration says; never a number of requests */
#define AGENTS 4U /* the Agents of one call remembered at once; one more is not known and is refused */
/* An Agent now in the Room, as LiveKit's participant info names it. The kind comes from the server-signed join token and the
 * SFU writes the sender's identity on every RPC request, so neither is the caller's own word. */
typedef struct { char identity[129], sid[65]; } agent_t;
struct onesay_rtc_rpc_owner {
    onesay_esp32_rtc_t *session;
    onesay_rtc_rpc_receive_config_t config;
    char *reply;
    atomic_bool busy, enabled;
    atomic_flag ids_lock; /* guards seen/seen_count; try-lock only, never waits */
    atomic_bool agents_only; /* only an Agent may call: the server-authorized mode, or the policy's agent_callers_only */
    bool installed, install_attempted;
    atomic_bool stopped; /* close's stop */
    atomic_flag agents_lock; /* guards agents; held for a few string compares only */
    agent_t agents[AGENTS];
    size_t slot, seen_count;
    onesay_rtc_local_time_t time;
    onesay_rtc_rpc_policy_config_t policy; /* the installed local configuration, its clock included */
    char seen[REQUEST_IDS][37]; /* oldest first */
};
/* The pinned handler signature has no registration context and the native
 * manager passes NULL. Each prepared instance owns one explicit trampoline
 * slot; a slot is reused only after successful Room destroy joined callbacks.
 * This is callback correlation only, never an authority or Room registry. */
static _Atomic(onesay_rtc_rpc_owner_t *) slots[SLOTS];
static void dispatch(size_t, const livekit_rpc_invocation_t *);
static void slot0(const livekit_rpc_invocation_t *invocation, void *unused) {(void)unused;dispatch(0U,invocation);}
static void slot1(const livekit_rpc_invocation_t *invocation, void *unused) {(void)unused;dispatch(1U,invocation);}
static const livekit_rpc_handler_t trampolines[SLOTS]={slot0,slot1};

static size_t length(const char *s,size_t max) {if(!s)return max;size_t n=0;while(n<max&&s[n])++n;return n;}
static bool utf8(const char *s,size_t n) {
    for(size_t i=0;i<n;) {
        const uint8_t c=(uint8_t)s[i];size_t k;uint32_t v;
        if(c<0x80U){if(!c)return false;++i;continue;}
        if(c>=0xc2U&&c<=0xdfU){k=1;v=c&0x1fU;}
        else if(c>=0xe0U&&c<=0xefU){k=2;v=c&0x0fU;}
        else if(c>=0xf0U&&c<=0xf4U){k=3;v=c&0x07U;}
        else return false;
        if(k>=n-i)return false;
        for(size_t j=1;j<=k;++j){const uint8_t d=(uint8_t)s[i+j];if((d&0xc0U)!=0x80U)return false;v=(v<<6U)|(d&0x3fU);}
        if((k==2&&v<0x800U)||(k==3&&v<0x10000U)||v>0x10ffffU||(v>=0xd800U&&v<=0xdfffU))return false;
        i+=k+1;
    }
    return true;
}
static bool enter(onesay_rtc_rpc_owner_t *o) {bool expected=false;return o&&atomic_compare_exchange_strong(&o->busy,&expected,true);}
static void leave(onesay_rtc_rpc_owner_t *o) {atomic_store(&o->busy,false);}
static bool selected(const onesay_rtc_rpc_owner_t *o,const char *method) {
    for(size_t i=0;i<o->config.method_count;++i)if(!strcmp(method,o->config.methods[i].method))return true;
    return false;
}
static bool current(onesay_rtc_rpc_owner_t *o) {
    bool ok=atomic_load(&o->enabled)&&o->installed&&o->policy.clock.now_unix_ms&&!atomic_load(&o->session->closed);
    if(ok) {
        ok=onesay_rtc_local_time_read(&o->time,&o->policy.clock)&&atomic_load(&o->enabled);
    }
    if(!ok)atomic_store(&o->enabled,false);
    return ok;
}
/* LiveKit's client gives an RPC handler the caller's identity and no kind (client-sdk-esp32 rpc_manager.c), and has no lookup of a
 * participant; on_participant_info gives the kind. The engine task writes here, a peer thread reads. The holder never blocks, so the
 * other side yields a tick instead of losing an update or refusing an Agent. */
static void agents_enter(onesay_rtc_rpc_owner_t *o) {while(atomic_flag_test_and_set(&o->agents_lock))vTaskDelay(1);}
static void agents_leave(onesay_rtc_rpc_owner_t *o) {atomic_flag_clear(&o->agents_lock);}
static bool agent_caller(onesay_rtc_rpc_owner_t *o,const char *identity,char *sid_out,size_t sid_cap) {
    const size_t caller=length(identity,129U);bool found=false;
    if(sid_out&&sid_cap)sid_out[0]='\0';
    if(!caller||caller>128U)return false;
    agents_enter(o);
    for(size_t i=0;i<AGENTS&&!found;++i) {
        if(o->agents[i].identity[0]&&!strcmp(o->agents[i].identity,identity)) {
            found=true;
            if(sid_out&&sid_cap) {
                const size_t n=length(o->agents[i].sid,sid_cap-1U);
                memcpy(sid_out,o->agents[i].sid,n);sid_out[n]='\0';
            }
        }
    }
    agents_leave(o);return found;
}
void onesay_rtc_rpc_owner_agents(onesay_esp32_rtc_t *s,const livekit_participant_info_t *info) {
    if(!s||!s->rpc||!info||!info->identity||!info->sid)return;
    const size_t identity=length(info->identity,129U),sid=length(info->sid,65U);
    if(!identity||identity>128U||!sid||sid>64U)return;
    onesay_rtc_rpc_owner_t *o=s->rpc;agent_t *entry=NULL,*empty=NULL;
    const bool here=info->kind==LIVEKIT_PARTICIPANT_KIND_AGENT&&info->state!=LIVEKIT_PARTICIPANT_STATE_DISCONNECTED;
    agents_enter(o);
    for(size_t i=0;i<AGENTS;++i) {
        if(!o->agents[i].identity[0]){if(!empty)empty=&o->agents[i];}
        else if(!strcmp(o->agents[i].identity,info->identity))entry=&o->agents[i];
    }
    if(here) {
        if(!entry)entry=empty;
        if(entry){memcpy(entry->identity,info->identity,identity+1U);memcpy(entry->sid,info->sid,sid+1U);}
    }
    /* An old instance's late leave does not remove the instance that replaced it. */
    else if(entry&&(info->state!=LIVEKIT_PARTICIPANT_STATE_DISCONNECTED||!strcmp(entry->sid,info->sid)))memset(entry,0,sizeof(*entry));
    agents_leave(o);
}
/* The engine reports RECONNECTING before it joins again, and the new join names every participant before it sets up a peer connection
 * (engine.c map_engine_state, handle_join). Who left meanwhile is never reported, so nobody is kept over it. */
void onesay_rtc_rpc_owner_agents_forget(onesay_esp32_rtc_t *s) {
    if(!s||!s->rpc)return;
    agents_enter(s->rpc);memset(s->rpc->agents,0,sizeof(s->rpc->agents));agents_leave(s->rpc);
}
/* Request-ID tombstones. The pinned engine delivers RPC requests from the peer
 * thread of the server's primary transport (one peer thread per session), but
 * both peers are wired to the same handler, so dispatch may run on two threads;
 * owner calls (accept, destroy) never touch the tombstones. One try-lock
 * guards them. This is OneSay's own protection: the pinned rpc_manager.c does
 * not look for repeats. The newest REQUEST_IDS IDs are remembered and the oldest
 * is forgotten, so a Room has no number of requests; a forgotten ID that
 * comes again is executed again. Returns false for a remembered ID (no execution, no reply).
 * Under contention the ID is not recorded: it gets the fixed failure and must
 * not be executed. */
static bool tombstone(onesay_rtc_rpc_owner_t *o,const char *id,bool *recorded) {
    *recorded=false;
    if(length(id,37U)!=36U||atomic_flag_test_and_set(&o->ids_lock))return true;
    bool fresh=true;
    for(size_t i=0;i<o->seen_count;++i)if(!strcmp(o->seen[i],id)){fresh=false;break;}
    if(fresh) {
        if(o->seen_count==REQUEST_IDS){memmove(o->seen,o->seen+1,(REQUEST_IDS-1U)*sizeof(o->seen[0]));--o->seen_count;}
        memcpy(o->seen[o->seen_count++],id,37U);*recorded=true;
    }
    atomic_flag_clear(&o->ids_lock);return fresh;
}
static void dispatch(size_t slot,const livekit_rpc_invocation_t *invocation) {
    onesay_rtc_rpc_owner_t *o=atomic_load(&slots[slot]);
    if(!invocation||!invocation->send_result)return;
    if(!o){(void)onesay_rtc_native_rpc_reply(invocation,NULL);return;}
    bool recorded=false;const bool entered=enter(o);
    char caller_sid[65]={0};
    /* The caller comes first and its ID is not recorded: else 64 refused requests of somebody else would push out an Agent's IDs. */
    if(atomic_load(&o->agents_only)&&!agent_caller(o,invocation->caller_identity,caller_sid,sizeof(caller_sid))) {
        (void)onesay_rtc_native_rpc_reply(invocation,NULL);if(entered)leave(o);
        return;
    }
    /* A concurrent public owner call is replacing or closing this policy. The
     * request is not executed and receives its single fixed failure; its ID is
     * recorded first, so a retransmission after the replacement is neither
     * executed nor answered again. */
    if(!entered){if(tombstone(o,invocation->id,&recorded))(void)onesay_rtc_native_rpc_reply(invocation,NULL);return;}
    const char *answer=NULL;bool reply=true;
    const onesay_rtc_rpc_method_t *method=NULL;
    if(!tombstone(o,invocation->id,&recorded)){reply=false;goto done;}
    /* Execute only a recorded ID: without a tombstone reply-once is unprovable. */
    if(!recorded)goto done;
    const size_t caller=length(invocation->caller_identity,129U);
    if(!current(o)||!invocation->method||!caller||caller>128U)goto done;
    for(size_t i=0;i<o->config.method_count;++i)if(!strcmp(invocation->method,o->config.methods[i].method))method=&o->config.methods[i];
    bool allowed=false;
    for(size_t i=0;method&&i<o->policy.method_count;++i)if(!strcmp(method->method,o->policy.methods[i]))allowed=true;
    if(!allowed)goto done;
    const char *payload=invocation->payload?invocation->payload:"";
    const size_t size=length(payload,ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES+1U);
    if(size>ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES||size>(size_t)o->policy.max_payload_bytes||!utf8(payload,size))goto done;
    /* participant_id stays empty: the caller is a LiveKit identity, not a OneSay ID. */
    const uint64_t started=o->time.elapsed; /* the deadline is told on your firmware's clock, and judged by the time that passed */
    onesay_rtc_rpc_request_t request={.payload=payload,.payload_length=size,.deadline_unix_ms=o->time.at+(uint64_t)o->policy.max_duration_ms};
    memcpy(request.method,method->method,sizeof(request.method));
    const size_t capacity=o->config.max_reply_bytes+1U;
    onesay_rtc_rpc_reply_t out={.payload=o->reply,.capacity=capacity,.length=0U};
    const onesay_err_t status=method->handler(o->config.context,&request,&out);
    /* Recheck the configuration and the local deadline after application work; a late or stale result becomes the fixed error. */
    if(status!=ONESAY_OK||out.payload!=o->reply||out.capacity!=capacity||out.length>o->config.max_reply_bytes||
        out.length>(size_t)o->policy.max_payload_bytes||!current(o)||
        o->time.elapsed-started>=(uint64_t)o->policy.max_duration_ms)goto done;
    o->reply[out.length]='\0';
    if(length(o->reply,out.length+1U)!=out.length||!utf8(o->reply,out.length))goto done;
    answer=o->reply;
done:
    if(reply)(void)onesay_rtc_native_rpc_reply(invocation,answer);
    size_t reply_clear_bytes=o->config.max_reply_bytes;
    onesay_json_secure_zero(o->reply,reply_clear_bytes+1U);
    leave(o);
}
bool onesay_rtc_rpc_owner_busy(const onesay_esp32_rtc_t *s) {return s&&s->rpc&&atomic_load(&s->rpc->busy);}
void onesay_rtc_rpc_owner_disable(onesay_esp32_rtc_t *s) {
    if(!s||!s->rpc)return;
    atomic_store(&s->rpc->stopped,true);atomic_store(&s->rpc->enabled,false);
}
onesay_err_t onesay_esp32_rtc_prepare_rpc_receive(onesay_esp32_rtc_t *s,const onesay_rtc_rpc_receive_config_t *input) {
    if(!s||!input||s->rpc||s->connect_attempted||s->room||atomic_load(&s->closed)||
        atomic_load(&s->state)!=ONESAY_RTC_PREPARED||!input->method_count||input->method_count>ONESAY_RTC_RPC_RECEIVE_METHODS||
        !input->max_reply_bytes||input->max_reply_bytes>ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES)return ONESAY_ERR_INVALID_ARG;
    for(size_t i=0;i<input->method_count;++i) {
        if(!input->methods[i].handler||!onesay_rtc_packet_topic_valid(input->methods[i].method))return ONESAY_ERR_INVALID_ARG;
        for(size_t j=0;j<i;++j)if(!strcmp(input->methods[i].method,input->methods[j].method))return ONESAY_ERR_INVALID_ARG;
    }
    onesay_rtc_rpc_owner_t *o=calloc(1,sizeof(*o));if(!o)return ONESAY_ERR_NO_MEMORY;
    o->reply=calloc(1,input->max_reply_bytes+1U);if(!o->reply){free(o);return ONESAY_ERR_NO_MEMORY;}
    /* Copied method bytes are the stable native registration keys until destroy. */
    o->config=*input;o->session=s;atomic_init(&o->busy,false);atomic_init(&o->enabled,false);atomic_flag_clear(&o->ids_lock);atomic_flag_clear(&o->agents_lock);
    atomic_init(&o->agents_only,false);atomic_init(&o->stopped,false);
    for(o->slot=0;o->slot<SLOTS;++o->slot) {
        onesay_rtc_rpc_owner_t *expected=NULL;
        if(atomic_compare_exchange_strong(&slots[o->slot],&expected,o))break;
    }
    if(o->slot==SLOTS){free(o->reply);free(o);return ONESAY_ERR_NO_MEMORY;}
    s->rpc=o;return ONESAY_OK;
}
onesay_err_t onesay_rtc_rpc_owner_install(onesay_esp32_rtc_t *s) {
    if(!s)return ONESAY_ERR_INVALID_ARG;
    if(!s->rpc)return ONESAY_OK;
    onesay_rtc_rpc_owner_t *o=s->rpc;
    if(o->install_attempted||!s->room||atomic_load(&s->closed))return ONESAY_ERR_INVALID_ARG;
    o->install_attempted=true;
    const onesay_rtc_rpc_method_t *methods=o->config.methods;
    size_t count=o->config.method_count;
    onesay_err_t result=onesay_rtc_native_install_rpc_methods(s,methods,count,trampolines[o->slot]);
    o->installed=result==ONESAY_OK;return result;
}
/* Your firmware's local configuration: prepared, unique methods and bounds as the public header states; a clock. */
static bool policy_valid(const onesay_rtc_rpc_owner_t *o,const onesay_rtc_rpc_policy_config_t *p) {
    if(!p->clock.now_unix_ms||p->method_count>ONESAY_RTC_RPC_RECEIVE_METHODS)return false;
    for(size_t i=0;i<p->method_count;++i) {
        if(!onesay_rtc_packet_topic_valid(p->methods[i])||!selected(o,p->methods[i]))return false;
        for(size_t j=0;j<i;++j)if(!strcmp(p->methods[i],p->methods[j]))return false;
    }
    return p->max_payload_bytes>=1U&&p->max_payload_bytes<=ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES&&p->max_duration_ms>=1U&&
        p->max_duration_ms<=60000U&&p->max_request_ids>=1U&&p->max_request_ids<=REQUEST_IDS;
}
onesay_err_t onesay_esp32_rtc_configure_rpc_receive(onesay_esp32_rtc_t *s,const onesay_rtc_rpc_policy_config_t *input) {
    if(!s||!s->rpc||!input||!s->rpc->installed||atomic_load(&s->closed))return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_rpc_owner_t *o=s->rpc;
    /* A handler running on the native thread holds the owner: refused, never waited for. */
    if(!enter(o))return ONESAY_ERR_INVALID_ARG;
    /* An independent snapshot precedes the clock call; the caller's storage is borrowed only until return. */
    const onesay_rtc_rpc_policy_config_t copy=*input;
    onesay_err_t result=ONESAY_ERR_INVALID_ARG;
    atomic_store(&o->enabled,false);
    if(!policy_valid(o,&copy))goto done;
    if(!copy.method_count){o->policy=copy;atomic_store(&o->agents_only,copy.agent_callers_only);result=ONESAY_OK;goto done;} /* every request refused */
    if(!onesay_rtc_local_time_read(&o->time,&copy.clock))goto done;
    o->policy=copy;atomic_store(&o->agents_only,copy.agent_callers_only);
    atomic_store(&o->enabled,true);result=ONESAY_OK;
done:
    leave(o);return result;
}
void onesay_rtc_rpc_owner_destroy(onesay_esp32_rtc_t *s) {
    if(!s||!s->rpc)return;
    /* Only after successful Room destruction has joined native callbacks. */
    onesay_rtc_rpc_owner_t *o=s->rpc,*expected=o;atomic_store(&o->enabled,false);atomic_store(&o->busy,true);
    (void)atomic_compare_exchange_strong(&slots[o->slot],&expected,NULL);
    size_t reply_clear_bytes=o->config.max_reply_bytes;
    onesay_json_secure_zero(o->reply,reply_clear_bytes+1U);
    free(o->reply);
    onesay_json_secure_zero(o,sizeof(*o));free(o);s->rpc=NULL;
}
