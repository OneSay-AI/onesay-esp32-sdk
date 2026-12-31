#include "stream_owner.h"
#include "stream_native.h"
#include "../protocol/json.h"
#include <stdlib.h>
#include <string.h>

/* LiveKit's grant only. The
 * topics and bounds are your firmware's local configuration; any participant of the one-call Room may send. There is no Control
 * policy, peer binding or in-call expiry. */

typedef struct {
    char native_id[37];
    onesay_rtc_received_stream_t public;
    uint64_t started, bytes, next_chunk;
    uint32_t frames;
    bool active, accepted;
} received_stream_t;
struct onesay_rtc_stream_owner {
    onesay_esp32_rtc_t *session;
    onesay_rtc_stream_receive_config_t config;
    atomic_bool busy, enabled, missed;
    bool installed, install_attempted;
    onesay_rtc_local_time_t time;
    onesay_rtc_stream_policy_config_t policy; /* the installed local configuration, its clock included */
    uint32_t last_handle;
    size_t seen_count;
    received_stream_t streams[64]; /* the active streams, and the newest finished ones, whose IDs are not taken again */
};
static size_t length(const char *s,size_t max) {if(!s)return max;size_t n=0;while(n<max&&s[n])++n;return n;}
static bool stream_id(const char *s) {
    size_t n=length(s,37);if(!n||n>36)return false;
    for(size_t i=0;i<n;++i) if(!((s[i]>='a'&&s[i]<='z')||(s[i]>='A'&&s[i]<='Z')||
        (s[i]>='0'&&s[i]<='9')||s[i]=='_'||s[i]=='-'))return false;
    return true;
}
static bool enter(onesay_rtc_stream_owner_t *o) {
    bool expected=false;
    return o&&atomic_compare_exchange_strong(&o->busy,&expected,true);
}
/* A native event that meets a poll or a configure is lost: the next holder fails the streams it may have belonged to. Later ones go on. */
static bool enter_event(onesay_rtc_stream_owner_t *o) {
    if(enter(o))return true;
    if(o)atomic_store(&o->missed,true);
    return false;
}
static void leave(onesay_rtc_stream_owner_t *o) {atomic_store(&o->busy,false);}
static void finish(onesay_rtc_stream_owner_t *o,received_stream_t *r,onesay_err_t result) {
    if(!r->active)return;
    r->active=false;
    if(r->accepted)o->config.on_end(o->config.context,r->public.local_handle,result);
    r->accepted=false;
}
static void stop_all(onesay_rtc_stream_owner_t *o) {
    for(size_t i=0;i<o->seen_count;++i)finish(o,&o->streams[i],ONESAY_ERR_PROTOCOL);
}
static bool current(onesay_rtc_stream_owner_t *o,uint64_t *now) {
    bool ok=atomic_load(&o->enabled)&&o->installed&&o->policy.clock.now_unix_ms&&!atomic_load(&o->session->closed);
    if(ok) {
        ok=onesay_rtc_local_time_read(&o->time,&o->policy.clock)&&atomic_load(&o->enabled);
        if(ok)*now=o->time.elapsed;
    }
    if(!ok){atomic_store(&o->enabled,false);stop_all(o);}
    return ok;
}
static bool ready(onesay_rtc_stream_owner_t *o,uint64_t *now) {
    if(!current(o,now))return false;
    if(atomic_exchange(&o->missed,false))stop_all(o);
    for(size_t i=0;i<o->seen_count;++i) {
        received_stream_t *r=&o->streams[i];
        if(r->active&&*now-r->started>=(uint64_t)o->policy.max_duration_ms)finish(o,r,ONESAY_ERR_PROTOCOL);
    }
    return atomic_load(&o->enabled);
}
static received_stream_t *find(onesay_rtc_stream_owner_t *o,const char *id) {
    if(!stream_id(id))return NULL;
    for(size_t i=0;i<o->seen_count;++i)if(!strcmp(o->streams[i].native_id,id))return &o->streams[i];
    return NULL;
}
static received_stream_t *oldest(onesay_rtc_stream_owner_t *o,bool active,const char *topic) {
    received_stream_t *r=NULL;
    for(size_t i=0;i<o->seen_count;++i) {
        received_stream_t *v=&o->streams[i];
        if(v->active==active&&(!topic||!strcmp(v->public.topic,topic))&&(!r||v->public.local_handle<r->public.local_handle))r=v;
    }
    return r;
}
static void on_open(const livekit_data_stream_header_t *header,void *context) {
    onesay_rtc_stream_owner_t *o=context;if(!enter_event(o))return;
    uint64_t now=0;
    if(!ready(o,&now)||!header||!stream_id(header->stream_id)||
        !length(header->sender_identity,129)||length(header->sender_identity,129)>128||
        !onesay_rtc_stream_topic_valid(header->topic)||header->timestamp<0||
        (header->has_total_length&&header->total_length>o->policy.max_stream_bytes))goto done;
    bool topic=false;size_t active=0,on_topic=0;
    for(size_t i=0;i<o->policy.topic_count;++i)if(!strcmp(header->topic,o->policy.topics[i]))topic=true;
    if(!topic||find(o,header->stream_id))goto done;
    for(size_t i=0;i<o->seen_count;++i)if(o->streams[i].active) {
        ++active;if(!strcmp(o->streams[i].public.topic,header->topic))++on_topic;
    }
    /* The native reader opens a stream only on a free registration, so a topic that looks full here has one whose end was lost. */
    if(on_topic>=onesay_rtc_stream_topic_readers(header->topic)) {
        finish(o,oldest(o,true,header->topic),ONESAY_ERR_PROTOCOL);--active;
    }
    if(active>=(size_t)o->policy.max_concurrent_streams)goto done;
    received_stream_t *r=o->seen_count<(size_t)o->policy.max_stream_ids?&o->streams[o->seen_count++]:oldest(o,false,NULL);
    if(!r)goto done;
    memset(r,0,sizeof(*r));
    memcpy(r->native_id,header->stream_id,strlen(header->stream_id)+1);
    r->public.local_handle=++o->last_handle; /* participant_id stays empty: the sender is a LiveKit identity */
    memcpy(r->public.topic,header->topic,strlen(header->topic)+1);
    r->public.is_text=header->is_text;r->public.has_total_bytes=header->has_total_length;
    r->public.total_bytes=header->has_total_length?header->total_length:0;
    r->started=now;r->frames=1;r->active=true;
    r->public.sender_identity=header->sender_identity;
    r->accepted=o->config.on_open(o->config.context,&r->public)==ONESAY_OK;
    r->public.sender_identity=NULL;
    if(!r->accepted)r->active=false;
    else if(!current(o,&now))finish(o,r,ONESAY_ERR_PROTOCOL);
done:
    leave(o);
}
static void on_recv(const livekit_data_stream_chunk_t *chunk,void *context) {
    onesay_rtc_stream_owner_t *o=context;if(!enter_event(o))return;
    uint64_t now=0;
    if(!ready(o,&now)||!chunk)goto done;
    received_stream_t *r=find(o,chunk->stream_id);if(!r||!r->active)goto done;
    if(chunk->chunk_index!=r->next_chunk||r->frames>=(uint32_t)o->policy.max_frames_per_stream||
        (!chunk->content&&chunk->content_size)||chunk->content_size>(uint64_t)o->policy.max_wire_bytes||
        chunk->content_size>o->policy.max_stream_bytes-r->bytes||
        (r->public.has_total_bytes&&chunk->content_size>r->public.total_bytes-r->bytes)) {
        finish(o,r,ONESAY_ERR_PROTOCOL);goto done;
    }
    ++r->next_chunk;++r->frames;r->bytes+=chunk->content_size;
    if(o->config.on_chunk(o->config.context,r->public.local_handle,chunk->content,chunk->content_size)!=ONESAY_OK)
        finish(o,r,ONESAY_ERR_PROTOCOL);
    else (void)current(o,&now);
done:
    leave(o);
}
static void on_close(const livekit_data_stream_trailer_t *trailer,void *context) {
    onesay_rtc_stream_owner_t *o=context;if(!enter_event(o))return;
    uint64_t now=0;
    if(!ready(o,&now)||!trailer)goto done;
    received_stream_t *r=find(o,trailer->stream_id);if(!r||!r->active)goto done;
    bool ok=trailer->reason&&trailer->reason[0]=='\0'&&r->frames<(uint32_t)o->policy.max_frames_per_stream&&
        (!r->public.has_total_bytes||r->bytes==r->public.total_bytes);
    finish(o,r,ok?ONESAY_OK:ONESAY_ERR_PROTOCOL);
done:
    leave(o);
}
bool onesay_rtc_stream_owner_busy(const onesay_esp32_rtc_t *s) {return s&&s->streams&&atomic_load(&s->streams->busy);}
void onesay_rtc_stream_owner_disable(onesay_esp32_rtc_t *s) {if(s&&s->streams)atomic_store(&s->streams->enabled,false);}
onesay_err_t onesay_esp32_rtc_prepare_stream_receive(onesay_esp32_rtc_t *s,const onesay_rtc_stream_receive_config_t *input) {
    if(!s||!input||s->streams||s->connect_attempted||s->room||atomic_load(&s->closed)||
        atomic_load(&s->state)!=ONESAY_RTC_PREPARED||!input->topic_count||input->topic_count>4||
        !input->on_open||!input->on_chunk||!input->on_end)return ONESAY_ERR_INVALID_ARG;
    size_t readers=0;
    for(size_t i=0;i<input->topic_count;++i) {
        if(!onesay_rtc_stream_topic_valid(input->topics[i]))return ONESAY_ERR_INVALID_ARG;
        for(size_t j=0;j<i;++j)if(!strcmp(input->topics[i],input->topics[j]))return ONESAY_ERR_INVALID_ARG;
        readers+=onesay_rtc_stream_topic_readers(input->topics[i]);
    }
    if(readers>ONESAY_RTC_STREAM_RECEIVE_TOPICS)return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_stream_owner_t *o=calloc(1,sizeof(*o));if(!o)return ONESAY_ERR_NO_MEMORY;
    o->config=*input;o->session=s;atomic_init(&o->busy,false);atomic_init(&o->enabled,false);atomic_init(&o->missed,false);s->streams=o;
    return ONESAY_OK;
}
onesay_err_t onesay_rtc_stream_owner_install(onesay_esp32_rtc_t *s) {
    if(!s)return ONESAY_ERR_INVALID_ARG;
    if(!s->streams)return ONESAY_OK;
    onesay_rtc_stream_owner_t *o=s->streams;
    if(o->install_attempted||!s->room||atomic_load(&s->closed))return ONESAY_ERR_INVALID_ARG;
    o->install_attempted=true;
    const livekit_data_stream_handler_t handler={.on_open=on_open,.on_recv=on_recv,.on_close=on_close,.ctx=o};
    onesay_err_t result=onesay_rtc_native_install_stream_topics(s,o->config.topics,o->config.topic_count,&handler);
    o->installed=result==ONESAY_OK;return result;
}
/* Your firmware's local configuration: prepared, unique topics and bounds as the public header states; a clock. */
static bool policy_valid(const onesay_rtc_stream_owner_t *o,const onesay_rtc_stream_policy_config_t *p) {
    if(!p->clock.now_unix_ms||p->topic_count>ONESAY_RTC_STREAM_RECEIVE_TOPICS)return false;
    for(size_t i=0;i<p->topic_count;++i) {
        if(!onesay_rtc_stream_topic_valid(p->topics[i]))return false;
        bool prepared=false;
        for(size_t j=0;j<o->config.topic_count;++j)if(!strcmp(p->topics[i],o->config.topics[j]))prepared=true;
        for(size_t j=0;j<i;++j)if(!strcmp(p->topics[i],p->topics[j]))return false;
        if(!prepared)return false;
    }
    return p->max_stream_bytes>=1U&&p->max_stream_bytes<=1048576U&&p->max_duration_ms>=1U&&p->max_duration_ms<=3600000U&&
        p->max_concurrent_streams>=1U&&p->max_concurrent_streams<=4U&&p->max_stream_ids>=1U&&p->max_stream_ids<=64U&&
        p->max_concurrent_streams<=p->max_stream_ids&&p->max_frames_per_stream>=1U&&p->max_frames_per_stream<=65536U&&
        p->max_wire_bytes>=1U&&p->max_wire_bytes<=65536U;
}
onesay_err_t onesay_esp32_rtc_configure_stream_receive(onesay_esp32_rtc_t *s,const onesay_rtc_stream_policy_config_t *input) {
    if(!s||!s->streams||!input||!s->streams->installed||atomic_load(&s->closed))return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_stream_owner_t *o=s->streams;
    /* A native callback holding the owner: refused, never waited for. */
    if(!enter(o))return ONESAY_ERR_INVALID_ARG;
    /* An independent snapshot precedes the clock call; the caller's storage is borrowed only until return. */
    const onesay_rtc_stream_policy_config_t copy=*input;
    onesay_err_t result=ONESAY_ERR_INVALID_ARG;
    atomic_store(&o->enabled,false);stop_all(o);
    if(!policy_valid(o,&copy))goto done;
    if(!copy.topic_count){o->policy=copy;result=ONESAY_OK;goto done;} /* consumption stopped */
    if(!onesay_rtc_local_time_read(&o->time,&copy.clock))goto done;
    o->policy=copy;
    atomic_store(&o->enabled,true);result=ONESAY_OK;
done:
    leave(o);return result;
}
onesay_err_t onesay_esp32_rtc_poll_stream_receive(onesay_esp32_rtc_t *s) {
    if(!s||!s->streams)return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_stream_owner_t *o=s->streams;if(!enter(o))return ONESAY_ERR_PROTOCOL;
    uint64_t now=0;bool ok=ready(o,&now);leave(o);return ok?ONESAY_OK:ONESAY_ERR_INVALID_ARG;
}
void onesay_rtc_stream_owner_destroy(onesay_esp32_rtc_t *s) {
    if(!s||!s->streams)return;
    /* Only after successful Room destruction has joined native callbacks. */
    onesay_rtc_stream_owner_t *o=s->streams;atomic_store(&o->enabled,false);
    atomic_store(&o->busy,true);stop_all(o);onesay_json_secure_zero(o,sizeof(*o));free(o);s->streams=NULL;
}
