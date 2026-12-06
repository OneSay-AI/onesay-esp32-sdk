#include "packet_native.h"
#include <string.h>

static size_t bounded(const char *v, size_t limit) {
    if (!v) return limit + 1U;
    size_t n = 0;
    while (n <= limit && v[n]) ++n;
    return n;
}
/* A LiveKit participant identity as a destination: 1..128 bytes without a control character. */
static bool identity(const char *v) {
    const size_t n = bounded(v, ONESAY_RTC_PACKET_IDENTITY_MAX_BYTES);
    if (n == 0U || n > ONESAY_RTC_PACKET_IDENTITY_MAX_BYTES) return false;
    for (size_t i = 0; i < n; ++i) if ((unsigned char)v[i] < 0x20U || (unsigned char)v[i] == 0x7fU) return false;
    return true;
}
onesay_err_t onesay_rtc_native_publish_packet(onesay_esp32_rtc_t *s,
    const onesay_rtc_packet_config_t *c, const onesay_rtc_packet_send_t *o) {
    if (!s || !c || !o || !s->room || atomic_load(&s->closed) || atomic_load(&s->state) != ONESAY_RTC_CONNECTED ||
        !s->admission.capabilities.data_packets || c->topic_count > ONESAY_RTC_PACKET_SEND_TOPICS ||
        !onesay_rtc_packet_topic_valid(o->topic) || o->destination_count > ONESAY_RTC_PACKET_MAX_DESTINATIONS ||
        (o->destination_count && !o->destination_identities) || (!o->payload && o->payload_length))
        return ONESAY_ERR_INVALID_ARG;
    bool topic_found = false;
    for (size_t i = 0; i < c->topic_count; ++i)
        if (!strcmp(c->topics[i], o->topic)) topic_found = true;
    if (!topic_found) return ONESAY_ERR_INVALID_ARG;
    /* Conservative wire admission, not a second protobuf codec. At locked fbf09edf the official public call sets only
     * UserPacket.payload/topic and DataPacket.destination_identities: a <=64-byte topic, two <=3-byte length wrappers and
     * each identity with its tag and length. Reserve 128 bytes plus each identity's length plus 4 instead of claiming the
     * payload limit covers the complete envelope. livekit-server still measures the actual packet and enforces the grant. */
    size_t overhead = 128U;
    for (size_t i = 0; i < o->destination_count; ++i) {
        if (!identity(o->destination_identities[i])) return ONESAY_ERR_INVALID_ARG;
        for (size_t j = 0; j < i; ++j)
            if (!strcmp(o->destination_identities[i], o->destination_identities[j])) return ONESAY_ERR_INVALID_ARG;
        overhead += strlen(o->destination_identities[i]) + 4U;
    }
    const size_t limit = o->reliable ? ONESAY_RTC_PACKET_RELIABLE_MAX_WIRE_BYTES : ONESAY_RTC_PACKET_LOSSY_MAX_WIRE_BYTES;
    if (limit < overhead || o->payload_length > limit - overhead) return ONESAY_ERR_INVALID_ARG;
    /* The pinned official implementation copies and encodes synchronously. It owns channel selection/buffering/transport.
     * No destination is LiveKit's own broadcast to the Room. No business receipt is made. */
    static uint8_t empty_payload;
    livekit_data_payload_t payload = {.bytes = o->payload_length ? (uint8_t *)o->payload : &empty_payload, .size = o->payload_length};
    livekit_data_publish_options_t options = {.payload = &payload, .topic = (char *)o->topic, .lossy = !o->reliable,
        .destination_identities = (char **)o->destination_identities, .destination_identities_count = (int)o->destination_count};
    switch (livekit_room_publish_data(s->room, &options)) {
        case LIVEKIT_ERR_NONE: return ONESAY_OK;
        case LIVEKIT_ERR_NO_MEM: return ONESAY_ERR_NO_MEMORY;
        case LIVEKIT_ERR_INVALID_ARG:
        case LIVEKIT_ERR_INVALID_STATE: return ONESAY_ERR_INVALID_ARG;
        default: return ONESAY_ERR_PROTOCOL;
    }
}
