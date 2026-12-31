#ifndef ONESAY_INTERNAL_RTC_PACKET_H
#define ONESAY_INTERNAL_RTC_PACKET_H
#include <stdbool.h>
#include <stddef.h>

/* The canonical app.* name grammar shared by packet topics, stream topics and RPC methods: "app." then dot-separated segments,
 * each starting with an ASCII letter or digit and continuing with letters, digits, '_' or '-', within 64 bytes. A local
 * consistency check only; livekit-server enforces the join token's grants (no Control packet policy). */
bool onesay_rtc_packet_topic_valid(const char *);
/* A topic this device may receive text or byte streams on: an app.* name, or LiveKit's own lk.transcription, on which an Agent sends the
 * words of a call. Its other lk.* topics (RPC, sessions) belong to the native runtime. */
bool onesay_rtc_stream_topic_valid(const char *);
/* The native reader takes one stream at a time per registration. lk.transcription takes two: the caller speaks while the Agent's text
 * is still being sent. */
size_t onesay_rtc_stream_topic_readers(const char *);
#endif
