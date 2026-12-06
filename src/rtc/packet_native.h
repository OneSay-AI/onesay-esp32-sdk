#ifndef ONESAY_INTERNAL_RTC_PACKET_NATIVE_H
#define ONESAY_INTERNAL_RTC_PACKET_NATIVE_H
#include "native.h"
#include "packet.h"

typedef struct {
    const uint8_t *payload;
    size_t payload_length;
    const char *topic;
    const char *const *destination_identities;
    size_t destination_count;
    bool reliable;
} onesay_rtc_packet_send_t;

/* Synchronous native handoff only; never delivery/business-commit evidence. LiveKit's way: the
 * join token's canPublishData is the grant and livekit-server enforces it; the configured topics are your firmware's local
 * configuration. There is no Control policy, peer binding or expiry here. The owner holds its external serialization
 * across this call; the configuration and all caller bytes stay alive and immutable until return. Calls reserve
 * 128 bytes plus each destination identity's length plus 4 inside the fixed wire bound; this deliberately rejects some
 * payloads the native codec could fit. Not callable from native callbacks or concurrently with close. There is no
 * queue/retry/cancellation. */
onesay_err_t onesay_rtc_native_publish_packet(onesay_esp32_rtc_t *,
    const onesay_rtc_packet_config_t *, const onesay_rtc_packet_send_t *);
#endif
