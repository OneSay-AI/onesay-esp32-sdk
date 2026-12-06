/* Generated from OneSay canonical specs. Source SHA-256: b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_ESP32_CONTRACT_H
#define ONESAY_ESP32_CONTRACT_H
#define ONESAY_ESP32_COMPONENT_NAME "onesay-esp32"
#define ONESAY_ESP32_COMPONENT_VERSION "0.1.11"
#define ONESAY_PLATFORM_CONTROL_API_PRODUCTION "https://api.onesay.com/v1"
#define ONESAY_PLATFORM_REALTIME_PRODUCTION "wss://realtime.onesay.com/v1"
#include "sdkconfig.h"
#define ONESAY_PLATFORM_CONTROL_API_CUSTOM CONFIG_ONESAY_CUSTOM_CONTROL_API_URL
#define ONESAY_PLATFORM_REALTIME_CUSTOM CONFIG_ONESAY_CUSTOM_REALTIME_URL
#include <stdbool.h>
#include <string.h>
#include "esp_log.h"
/* ONESAY_ENVIRONMENT_CUSTOM needs both URLs. Unset, it is refused here, before any network. */
static inline bool onesay_custom_endpoints_set(void) {
    if (strncmp(ONESAY_PLATFORM_CONTROL_API_CUSTOM, "https://", 8) == 0 && strncmp(ONESAY_PLATFORM_REALTIME_CUSTOM, "wss://", 6) == 0 &&
        strstr(ONESAY_PLATFORM_CONTROL_API_CUSTOM, "custom.invalid") == NULL && strstr(ONESAY_PLATFORM_REALTIME_CUSTOM, "custom.invalid") == NULL) return true;
    ESP_LOGE("onesay", "ONESAY_ENVIRONMENT_CUSTOM needs an https CONFIG_ONESAY_CUSTOM_CONTROL_API_URL and a wss CONFIG_ONESAY_CUSTOM_REALTIME_URL: set both in sdkconfig.defaults before idf.py set-target");
    return false;
}
#define ONESAY_ESP32_REALTIME_SUBPROTOCOL "onesay.realtime.v1"
#define ONESAY_ESP32_AUDIO_SAMPLE_RATE_HZ 16000U
#define ONESAY_ESP32_AUDIO_CHANNELS 1U
#define ONESAY_ESP32_DEFAULT_FRAME_SAMPLES 640U
#define ONESAY_ESP32_DEFAULT_FRAME_BYTES 1280U
#define ONESAY_ESP32_DEFAULT_REPLAY_MS 3000U
#define ONESAY_ESP32_DEFAULT_REPLAY_BYTES 96000U
#define ONESAY_ESP32_DEFAULT_EVENT_QUEUE_LENGTH 16U
#define ONESAY_ESP32_MAX_REPLAY_SLOTS 75U
#define ONESAY_ESP32_MAX_EVENT_QUEUE_LENGTH 16U
#define ONESAY_ESP32_DEFAULT_MAX_RECONNECT_ATTEMPTS 5U
typedef enum {
    ONESAY_OK = 0,
    ONESAY_ERR_INVALID_ARG = 1,
    ONESAY_ERR_NO_MEMORY = 2,
    ONESAY_ERR_WIFI_UNAVAILABLE = 3,
    ONESAY_ERR_DNS = 4,
    ONESAY_ERR_TLS = 5,
    ONESAY_ERR_AUTH = 6,
    ONESAY_ERR_GRANT = 7,
    ONESAY_ERR_TICKET_EXPIRED = 8,
    ONESAY_ERR_PROTOCOL = 9,
    ONESAY_ERR_AUDIO_FORMAT = 10,
    ONESAY_ERR_BUFFER_OVERFLOW = 11,
    ONESAY_ERR_RESUME_REJECTED = 12,
    ONESAY_ERR_PROVIDER = 13,
    ONESAY_ERR_RATE_LIMITED = 14,
    ONESAY_ERR_AUDIO_CAPTURE = 15,
    ONESAY_ERR_RESOURCE_BUSY = 16,
    ONESAY_ERR_CAPABILITY_REPORT_MISSING = 17,
    ONESAY_ERR_CAPABILITY_REPORT_STALE = 18,
    ONESAY_ERR_CAPABILITY_UNAVAILABLE = 19,
    ONESAY_ERR_SERVICE_UNAVAILABLE = 20,
} onesay_err_t;
static inline const char *onesay_error_canonical_code(onesay_err_t value) {
    switch (value) {
        case ONESAY_OK: return "";
        case ONESAY_ERR_INVALID_ARG: return "message_invalid";
        case ONESAY_ERR_NO_MEMORY: return "client_no_memory";
        case ONESAY_ERR_WIFI_UNAVAILABLE: return "client_network_unavailable";
        case ONESAY_ERR_DNS: return "client_network_unavailable";
        case ONESAY_ERR_TLS: return "client_network_unavailable";
        case ONESAY_ERR_AUTH: return "authentication_required";
        case ONESAY_ERR_GRANT: return "grant_missing";
        case ONESAY_ERR_TICKET_EXPIRED: return "ticket_expired";
        case ONESAY_ERR_PROTOCOL: return "protocol_sequence_conflict";
        case ONESAY_ERR_AUDIO_FORMAT: return "audio_format_unsupported";
        case ONESAY_ERR_BUFFER_OVERFLOW: return "client_buffer_overflow";
        case ONESAY_ERR_RESUME_REJECTED: return "resume_state_expired";
        case ONESAY_ERR_PROVIDER: return "provider_unavailable";
        case ONESAY_ERR_RATE_LIMITED: return "rate_limited";
        case ONESAY_ERR_AUDIO_CAPTURE: return "client_audio_capture_failed";
        case ONESAY_ERR_RESOURCE_BUSY: return "resource_busy";
        case ONESAY_ERR_CAPABILITY_REPORT_MISSING: return "device_capability_report_missing";
        case ONESAY_ERR_CAPABILITY_REPORT_STALE: return "device_capability_report_stale";
        case ONESAY_ERR_CAPABILITY_UNAVAILABLE: return "device_capability_unavailable";
        case ONESAY_ERR_SERVICE_UNAVAILABLE: return "service_unavailable";
        default: return "message_invalid";
    }
}
#endif
