#ifndef ONESAY_INTERNAL_RTC_PACKET_OWNER_H
#define ONESAY_INTERNAL_RTC_PACKET_OWNER_H
#include "native.h"

/* The packet owner holds your firmware's local packet configuration (no Control policy, peer binding or
 * expiry; the join token's canPublishData is the grant). It exists from the native connect when the admission carries the
 * data capability. No native callback reads or writes it. */
void onesay_rtc_packet_owner_start(onesay_esp32_rtc_t *);
/* The access token's subject (the Device's own LiveKit identity, 32 characters); false, out zeroed, otherwise. */
bool onesay_rtc_token_subject(const char *token, char out[33]);
void onesay_rtc_packet_owner_close(onesay_esp32_rtc_t *);
void onesay_rtc_packet_owner_destroy(onesay_esp32_rtc_t *);
#endif
