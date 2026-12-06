#ifndef ONESAY_INTERNAL_RTC_PACKET_H
#define ONESAY_INTERNAL_RTC_PACKET_H
#include <stdbool.h>

/* The canonical app.* name grammar shared by packet topics, stream topics and RPC methods: "app." then dot-separated segments,
 * each starting with an ASCII letter or digit and continuing with letters, digits, '_' or '-', within 64 bytes. A local
 * consistency check only; livekit-server enforces the join token's grants (no Control packet policy). */
bool onesay_rtc_packet_topic_valid(const char *);
#endif
