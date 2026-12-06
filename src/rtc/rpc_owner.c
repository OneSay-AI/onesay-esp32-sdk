#include "rpc_owner.h"
#include "rpc_native.h"
#include "packet_owner.h"
#include "../protocol/json.h"
#include "esp_log.h"
#include <stdlib.h>

static const char *TAG = "onesay_rtc_rpc";

/* In the default mode the
 * methods and bounds are your firmware's local configuration and any caller of the one-call Room may call (the join tokens' grants are
 * the fence). There is no Control policy, caller list, peer binding or in-call expiry. */
#define SLOTS 2U
#define REQUEST_IDS 64U
struct onesay_rtc_rpc_owner {
    onesay_esp32_rtc_t *session;
    onesay_rtc_rpc_receive_config_t config;
    char *reply;
    atomic_bool busy, enabled;
    atomic_flag ids_lock; /* guards seen/seen_count; try-lock only, never waits */
    bool installed, install_attempted;
    atomic_bool stopped; /* close's stop */
    size_t slot, seen_count;
    uint64_t last_now, issued;
    onesay_rtc_rpc_policy_config_t policy; /* the installed local configuration, its clock included */
    char seen[REQUEST_IDS][37];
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
static bool current(onesay_rtc_rpc_owner_t *o,uint64_t floor,uint64_t *now) {
    bool ok=atomic_load(&o->enabled)&&o->installed&&o->policy.clock.now_unix_ms&&!atomic_load(&o->session->closed);
    if(ok) {
        uint64_t t=o->policy.clock.now_unix_ms(o->policy.clock.context);
        ok=t&&t>=o->last_now&&t>=floor&&atomic_load(&o->enabled);
        if(ok){o->last_now=t;*now=t;}
    }
    if(!ok)atomic_store(&o->enabled,false);
    return ok;
}
/* Request-ID tombstones. The pinned engine delivers RPC requests from the peer
 * thread of the server's primary transport (one peer thread per session), but
 * both peers are wired to the same handler, so dispatch may run on two threads;
 * owner calls (accept, destroy) never touch the tombstones. One try-lock
 * guards them. Returns false for a repeated ID (no execution, no reply). Under
 * contention, or without a free tombstone, the ID is not recorded: it gets the
 * fixed failure and must not be executed. */
static bool tombstone(onesay_rtc_rpc_owner_t *o,const char *id,bool *recorded) {
    *recorded=false;
    if(length(id,37U)!=36U||atomic_flag_test_and_set(&o->ids_lock))return true;
    bool fresh=true;
    for(size_t i=0;i<o->seen_count;++i)if(!strcmp(o->seen[i],id)){fresh=false;break;}
    if(fresh&&o->seen_count<REQUEST_IDS){memcpy(o->seen[o->seen_count++],id,37U);*recorded=true;}
    atomic_flag_clear(&o->ids_lock);return fresh;
}
static void dispatch(size_t slot,const livekit_rpc_invocation_t *invocation) {
    onesay_rtc_rpc_owner_t *o=atomic_load(&slots[slot]);
    if(!invocation||!invocation->send_result)return;
    if(!o){(void)onesay_rtc_native_rpc_reply(invocation,NULL);return;}
    bool recorded=false;
    /* A concurrent public owner call is replacing or closing this policy. The
     * request is not executed and receives its single fixed failure; its ID is
     * recorded first, so a retransmission after the replacement is neither
     * executed nor answered again. */
    if(!enter(o)){if(tombstone(o,invocation->id,&recorded))(void)onesay_rtc_native_rpc_reply(invocation,NULL);return;}
    const char *answer=NULL;bool reply=true;uint64_t now=0U,after=0U;
    const onesay_rtc_rpc_method_t *method=NULL;
    if(!tombstone(o,invocation->id,&recorded)){reply=false;goto done;}
    /* Execute only a recorded ID: without a free tombstone reply-once is unprovable. */
    if(!recorded)goto done;
    const size_t caller=length(invocation->caller_identity,129U);
    if(!current(o,0U,&now)||o->issued>=(uint64_t)o->policy.max_request_ids||!invocation->method||!caller||caller>128U)goto done;
    for(size_t i=0;i<o->config.method_count;++i)if(!strcmp(invocation->method,o->config.methods[i].method))method=&o->config.methods[i];
    bool allowed=false;
    for(size_t i=0;method&&i<o->policy.method_count;++i)if(!strcmp(method->method,o->policy.methods[i]))allowed=true;
    if(!allowed)goto done;
    const char *payload=invocation->payload?invocation->payload:"";
    const size_t size=length(payload,ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES+1U);
    if(size>ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES||size>(size_t)o->policy.max_payload_bytes||!utf8(payload,size))goto done;
    /* participant_id stays empty: the caller is a LiveKit identity, not a OneSay ID. */
    onesay_rtc_rpc_request_t request={.payload=payload,.payload_length=size,.deadline_unix_ms=now+(uint64_t)o->policy.max_duration_ms};
    memcpy(request.method,method->method,sizeof(request.method));
    const size_t capacity=o->config.max_reply_bytes+1U;
    onesay_rtc_rpc_reply_t out={.payload=o->reply,.capacity=capacity,.length=0U};
    ++o->issued;
    const onesay_err_t status=method->handler(o->config.context,&request,&out);
    /* Recheck the configuration and the local deadline after application work; a late or stale result becomes the fixed error. */
    if(status!=ONESAY_OK||out.payload!=o->reply||out.capacity!=capacity||out.length>o->config.max_reply_bytes||
        out.length>(size_t)o->policy.max_payload_bytes||!current(o,now,&after)||after>=request.deadline_unix_ms)goto done;
    o->reply[out.length]='\0';
    if(length(o->reply,out.length+1U)!=out.length||!utf8(o->reply,out.length))goto done;
    answer=o->reply;
done:
    if(reply)(void)onesay_rtc_native_rpc_reply(invocation,answer);
    onesay_json_secure_zero(o->reply,o->config.max_reply_bytes+1U);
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
    o->config=*input;o->session=s;atomic_init(&o->busy,false);atomic_init(&o->enabled,false);atomic_flag_clear(&o->ids_lock);
    atomic_init(&o->stopped,false);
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
    onesay_err_t result=onesay_rtc_native_install_rpc_methods(s,o->config.methods,o->config.method_count,trampolines[o->slot]);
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
    if(!copy.method_count){o->policy=copy;o->issued=0U;result=ONESAY_OK;goto done;} /* every request refused */
    const uint64_t now=copy.clock.now_unix_ms(copy.clock.context);
    if(!now||now<o->last_now)goto done;
    o->policy=copy;o->last_now=now;o->issued=0U;
    atomic_store(&o->enabled,true);result=ONESAY_OK;
done:
    leave(o);return result;
}
void onesay_rtc_rpc_owner_destroy(onesay_esp32_rtc_t *s) {
    if(!s||!s->rpc)return;
    /* Only after successful Room destruction has joined native callbacks. */
    onesay_rtc_rpc_owner_t *o=s->rpc,*expected=o;atomic_store(&o->enabled,false);atomic_store(&o->busy,true);
    (void)atomic_compare_exchange_strong(&slots[o->slot],&expected,NULL);
    onesay_json_secure_zero(o->reply,o->config.max_reply_bytes+1U);free(o->reply);
    onesay_json_secure_zero(o,sizeof(*o));free(o);s->rpc=NULL;
}
