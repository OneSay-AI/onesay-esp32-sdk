#include "esp_websocket_client.h"
#include "sdkconfig.h"

/* LiveKit's signaling client sets no task_stack, so its TLS would run on the
 * WebSocket client's 4 KiB default, which overflowed on an ESP32-S3-BOX-3. Neither upstream offers a setting,
 * so a link-time wrapper gives an unset stack the configured size. Upstream source stays unmodified. */
#ifdef CONFIG_ONESAY_RTC_SIGNALING_TASK_STACK_SIZE
#define ONESAY_RTC_SIGNALING_TASK_STACK_BYTES CONFIG_ONESAY_RTC_SIGNALING_TASK_STACK_SIZE
#else
#define ONESAY_RTC_SIGNALING_TASK_STACK_BYTES 8192
#endif
_Static_assert(ONESAY_RTC_SIGNALING_TASK_STACK_BYTES >= 6144 && ONESAY_RTC_SIGNALING_TASK_STACK_BYTES <= 16384,
    "signaling client task stack out of range");

esp_websocket_client_handle_t __real_esp_websocket_client_init(const esp_websocket_client_config_t *config);
esp_websocket_client_handle_t __wrap_esp_websocket_client_init(const esp_websocket_client_config_t *config);

esp_websocket_client_handle_t __wrap_esp_websocket_client_init(const esp_websocket_client_config_t *config) {
    if (config == NULL || config->task_stack != 0) return __real_esp_websocket_client_init(config);
    esp_websocket_client_config_t sized = *config;
    sized.task_stack = ONESAY_RTC_SIGNALING_TASK_STACK_BYTES;
    return __real_esp_websocket_client_init(&sized);
}
