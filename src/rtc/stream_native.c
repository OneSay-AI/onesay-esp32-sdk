#include "stream_native.h"
#include "packet.h"
#include <string.h>

onesay_err_t onesay_rtc_native_install_stream_topics(onesay_esp32_rtc_t *session,
    const char topics[4][65], size_t count, const livekit_data_stream_handler_t *handler) {
    if (!session || !session->room || atomic_load(&session->closed) ||
        atomic_load(&session->state) != ONESAY_RTC_PREPARED || !topics ||
        count == 0U || count > 4U || !handler || !handler->on_recv)
        return ONESAY_ERR_INVALID_ARG;
    /* Validate the complete bounded list before the first native side effect.
     * Reuse the canonical topic grammar; do not add a second parser. */
    size_t readers = 0;
    for (size_t i = 0; i < count; ++i) {
        if (!onesay_rtc_stream_topic_valid(topics[i])) return ONESAY_ERR_INVALID_ARG;
        readers += onesay_rtc_stream_topic_readers(topics[i]);
        for (size_t j = 0; j < i; ++j)
            if (!strcmp(topics[i], topics[j])) return ONESAY_ERR_INVALID_ARG;
    }
    if (readers > 4U) return ONESAY_ERR_INVALID_ARG;
    for (size_t i = 0, reader = 0; i < count;) {
        switch (livekit_room_data_stream_topic_register(session->room, topics[i], handler)) {
            case LIVEKIT_ERR_NONE: break;
            case LIVEKIT_ERR_NO_MEM: return ONESAY_ERR_NO_MEMORY;
            case LIVEKIT_ERR_INVALID_ARG:
            case LIVEKIT_ERR_INVALID_STATE: return ONESAY_ERR_INVALID_ARG;
            default: return ONESAY_ERR_PROTOCOL;
        }
        if (++reader == onesay_rtc_stream_topic_readers(topics[i])) {
            ++i;
            reader = 0;
        }
    }
    return ONESAY_OK;
}
