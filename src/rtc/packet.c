#include "packet.h"
#include <stddef.h>
#include <string.h>

static bool terminated(const char *v, size_t capacity) {
    if (!v) return false;
    for (size_t i = 0; i < capacity; ++i) if (!v[i]) return true;
    return false;
}
static bool alnum_ascii(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}
bool onesay_rtc_packet_topic_valid(const char *v) {
    if (!terminated(v, 65U) || strlen(v) < 5U || strncmp(v, "app.", 4U)) return false;
    bool first = true;
    for (size_t i = 4; v[i]; ++i) {
        if (v[i] == '.') { if (first) return false; first = true; }
        else { if (first ? !alnum_ascii(v[i]) : !(alnum_ascii(v[i]) || v[i] == '_' || v[i] == '-')) return false; first = false; }
    }
    return !first;
}
static bool transcription(const char *v) {return terminated(v, 65U) && !strcmp(v, "lk.transcription");}
bool onesay_rtc_stream_topic_valid(const char *v) {return transcription(v) || onesay_rtc_packet_topic_valid(v);}
size_t onesay_rtc_stream_topic_readers(const char *v) {return transcription(v) ? 2U : 1U;}
