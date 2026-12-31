#include "rpc_native.h"
#include "packet.h"
#include <string.h>

onesay_err_t onesay_rtc_native_install_rpc_methods(onesay_esp32_rtc_t *session,
    const onesay_rtc_rpc_method_t *methods, size_t count, livekit_rpc_handler_t handler) {
    size_t max_methods = ONESAY_RTC_RPC_RECEIVE_METHODS;
    if (!session || !session->room || atomic_load(&session->closed) ||
        atomic_load(&session->state) != ONESAY_RTC_PREPARED || !methods ||
        count == 0U || count > max_methods || !handler)
        return ONESAY_ERR_INVALID_ARG;
    /* Validate the complete bounded list before the first native side effect.
     * Methods share the canonical packet topic grammar; no second parser. */
    for (size_t i = 0; i < count; ++i) {
        if (!onesay_rtc_packet_topic_valid(methods[i].method)) return ONESAY_ERR_INVALID_ARG;
        for (size_t j = 0; j < i; ++j)
            if (!strcmp(methods[i].method, methods[j].method)) return ONESAY_ERR_INVALID_ARG;
    }
    for (size_t i = 0; i < count; ++i) {
        switch (livekit_room_rpc_register(session->room, methods[i].method, handler)) {
            case LIVEKIT_ERR_NONE: break;
            case LIVEKIT_ERR_NO_MEM: return ONESAY_ERR_NO_MEMORY;
            case LIVEKIT_ERR_INVALID_ARG:
            case LIVEKIT_ERR_INVALID_STATE: return ONESAY_ERR_INVALID_ARG;
            default: return ONESAY_ERR_PROTOCOL;
        }
    }
    return ONESAY_OK;
}

bool onesay_rtc_native_rpc_reply(const livekit_rpc_invocation_t *invocation, const char *payload) {
    if (!invocation || !invocation->id || !invocation->send_result) return false;
    const livekit_rpc_result_t result = {
        .id = invocation->id,
        .code = payload ? LIVEKIT_RPC_RESULT_OK : LIVEKIT_RPC_RESULT_APPLICATION,
        .error_message = NULL,
        .payload = (char *)payload,
    };
    return invocation->send_result(&result, invocation->ctx);
}
