#include "onesay_client.h"

bool onesay_reconnect_allowed(onesay_err_t reason, uint32_t attempt) {
    if (attempt >= ONESAY_ESP32_DEFAULT_MAX_RECONNECT_ATTEMPTS) return false;
    switch (reason) {
        case ONESAY_ERR_AUTH:
        case ONESAY_ERR_GRANT:
        case ONESAY_ERR_TICKET_EXPIRED:
        case ONESAY_ERR_RESUME_REJECTED:
        case ONESAY_ERR_BUFFER_OVERFLOW:
        case ONESAY_ERR_NO_MEMORY:
        /* The Device publishes a fresh report (or fixes its microphone) before retrying. */
        case ONESAY_ERR_CAPABILITY_REPORT_MISSING:
        case ONESAY_ERR_CAPABILITY_REPORT_STALE:
        case ONESAY_ERR_CAPABILITY_UNAVAILABLE:
            return false;
        case ONESAY_ERR_WIFI_UNAVAILABLE:
        case ONESAY_ERR_DNS:
        case ONESAY_ERR_TLS:
        case ONESAY_ERR_PROVIDER:
        case ONESAY_ERR_RATE_LIMITED:
        /* The server says try again; the attempt bound still stops it. */
        case ONESAY_ERR_SERVICE_UNAVAILABLE:
            return true;
        default:
            return false;
    }
}

uint32_t onesay_reconnect_delay_ms(uint32_t attempt, uint32_t jitter_seed) {
    uint32_t bounded_attempt = attempt > 5U ? 5U : attempt;
    uint32_t base = 250U << bounded_attempt;
    uint32_t jitter = jitter_seed % 251U;
    uint32_t delay = base + jitter;
    return delay > 8000U ? 8000U : delay;
}
