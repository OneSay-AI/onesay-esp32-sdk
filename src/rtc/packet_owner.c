#include "packet_owner.h"
#include "packet_native.h"
#define ONESAY_JSON_TOKEN_LIMIT 256U
#define ONESAY_JSON_DEPTH_LIMIT 12U
#include "../protocol/json.h"
#include <stdlib.h>
#include <string.h>

/* LiveKit's grant only. The
 * owner keeps your firmware's local configuration; it is accessed only by the externally serialized public calls. */
struct onesay_rtc_packet_owner {
    onesay_rtc_packet_config_t config;
};

static size_t length(const char *v, size_t limit) {
    if (!v) return limit;
    size_t n=0U; while(n<limit && v[n]) ++n; return n;
}
static bool identity_valid(const char *v) {
    if(length(v,33U)!=32U) return false;
    for(size_t i=0;i<32U;++i) if(!((v[i]>='a'&&v[i]<='f')||(v[i]>='0'&&v[i]<='9'))) return false;
    return true;
}
static int b64(char c) {
    if(c>='A'&&c<='Z') return c-'A';
    if(c>='a'&&c<='z') return c-'a'+26;
    if(c>='0'&&c<='9') return c-'0'+52;
    if(c=='-') return 62;
    if(c=='_') return 63;
    return -1;
}
/* Official ESP32 public participant callbacks omit is_local. The admitted token's subject is the Device's own identity
 * (read by the server-authorized RPC mode). No signature verification or client authorization is inferred from this parse.
 * Token-sized workspace is heap-owned and completely erased on every exit. */
static bool subject(const char *token, char out[33]) {
    typedef struct { char payload[6145]; jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT]; } workspace_t;
    memset(out,0,33U);size_t size=length(token,8193U);if(!size||size==8193U) return false;
    const char *first=memchr(token,'.',size);if(!first||first==token) return false;
    const char *start=first+1,*second=memchr(start,'.',(size_t)(token+size-start));
    if(!second||second==start||second==token+size-1||memchr(second+1,'.',(size_t)(token+size-second-1))) return false;
    size_t encoded=(size_t)(second-start);if(encoded%4U==1U||encoded>8192U) return false;
    workspace_t *w=calloc(1U,sizeof(*w));if(!w) return false;
    bool ok=false;size_t used=0U;uint32_t bits=0U;unsigned count=0U;
    for(size_t i=0;i<encoded;++i) {
        int value=b64(start[i]);if(value<0) goto done;
        bits=(bits<<6U)|(uint32_t)value;count+=6U;
        if(count>=8U) {count-=8U;if(used>=sizeof(w->payload)-1U) goto done;w->payload[used++]=(char)((bits>>count)&255U);}
    }
    if(count && (bits&((1U<<count)-1U))) goto done;
    onesay_json_document_t doc={0};size_t copied=0U;
    ok=onesay_json_parse_document(w->payload,used,sizeof(w->payload)-1U,&doc,w->tokens,ONESAY_JSON_TOKEN_LIMIT)&&
        onesay_json_copy_small_string_field(&doc,0,"sub",out,33U,&copied)&&copied==32U&&identity_valid(out);
done:
    if(!ok) memset(out,0,33U);
    onesay_json_secure_zero(w,sizeof(*w));free(w);return ok;
}

bool onesay_rtc_token_subject(const char *token, char out[33]) {return subject(token,out);}

void onesay_rtc_packet_owner_start(onesay_esp32_rtc_t *s) {
    if(!s||s->packets||!s->admission.capabilities.data_packets) return;
    s->packets=calloc(1U,sizeof(*s->packets));
}
/* Topics are unique canonical app.* names; 0 turns sending off. */
static bool config_valid(const onesay_rtc_packet_config_t *c) {
    if(!c||c->topic_count>ONESAY_RTC_PACKET_SEND_TOPICS) return false;
    for(size_t i=0;i<c->topic_count;++i) {
        if(!onesay_rtc_packet_topic_valid(c->topics[i])) return false;
        for(size_t j=0;j<i;++j) if(!strcmp(c->topics[i],c->topics[j])) return false;
    }
    return true;
}
onesay_err_t onesay_esp32_rtc_configure_packet_policy(onesay_esp32_rtc_t *s,const onesay_rtc_packet_config_t *config) {
    if(!s||!s->packets||atomic_load(&s->closed)||!config_valid(config)) return ONESAY_ERR_INVALID_ARG;
    /* The configuration is copied; caller storage is borrowed only during this externally serialized call. */
    s->packets->config=*config;
    return ONESAY_OK;
}
onesay_err_t onesay_esp32_rtc_send_packet(onesay_esp32_rtc_t *s,const onesay_rtc_send_packet_t *packet) {
    if(!s||!s->packets||!packet) return ONESAY_ERR_INVALID_ARG;
    /* Caller storage is borrowed only during this externally serialized call. */
    const onesay_rtc_packet_send_t copied={.payload=packet->payload,.payload_length=packet->payload_length,.topic=packet->topic,
        .destination_identities=packet->destination_identities,.destination_count=packet->destination_count,.reliable=packet->reliable};
    return onesay_rtc_native_publish_packet(s,&s->packets->config,&copied);
}
void onesay_rtc_packet_owner_close(onesay_esp32_rtc_t *s) {
    if(s&&s->packets) memset(&s->packets->config,0,sizeof(s->packets->config));
}
void onesay_rtc_packet_owner_destroy(onesay_esp32_rtc_t *s) {
    if(!s||!s->packets) return;
    onesay_json_secure_zero(s->packets,sizeof(*s->packets));free(s->packets);s->packets=NULL;
}
