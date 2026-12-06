#include "rtc_smoke.h"

#include <stdio.h>
#include <sys/time.h>
#include <time.h>

#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#if !CONFIG_ONESAY_RTC_ENABLED
#error "rtc_smoke requires CONFIG_ONESAY_RTC_ENABLED: load components/onesay/sdkconfig.rtc.defaults first"
#endif

/* Board-agnostic ESP-IDF system services only: no GPIO, I2S, codec, BSP,
 * Wi-Fi, NVS or LiveKit call. Network, trusted UTC and secure storage are
 * your firmware's, established before onesay_rtc_smoke_configure returns OK. */
static onesay_err_t port_wait(void *context, uint32_t delay_ms) {
    (void)context;
    const TickType_t ticks = pdMS_TO_TICKS(delay_ms);
    vTaskDelay(ticks > 0U ? ticks : 1U);
    return ONESAY_OK;
}

static uint64_t port_monotonic_us(void *context) {
    (void)context;
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return 0U;
    return (uint64_t)now.tv_sec * 1000000U + (uint64_t)now.tv_nsec / 1000U;
}

static uint64_t port_now_unix_ms(void *context) {
    (void)context;
    struct timeval now;
    if (gettimeofday(&now, NULL) != 0 || now.tv_sec < 0) return 0U;
    return (uint64_t)now.tv_sec * 1000U + (uint64_t)now.tv_usec / 1000U;
}

static onesay_err_t port_websocket_now(void *context, char *output, size_t capacity) {
    (void)context;
    const time_t now = time(NULL);
    struct tm utc;
    if (output == NULL || capacity == 0U || gmtime_r(&now, &utc) == NULL ||
        strftime(output, capacity, "%Y-%m-%dT%H:%M:%SZ", &utc) == 0U) return ONESAY_ERR_INVALID_ARG;
    return ONESAY_OK;
}

static void port_heap(void *context, onesay_rtc_smoke_heap_t *output) {
    (void)context;
    const uint32_t internal = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    output->free_internal = (uint32_t)heap_caps_get_free_size(internal);
    output->free_spiram = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    output->minimum_free_internal = (uint32_t)heap_caps_get_minimum_free_size(internal);
    output->largest_internal_block = (uint32_t)heap_caps_get_largest_free_block(internal);
}

static uint32_t port_stack_high_water_bytes(void *context) {
    (void)context;
    /* ESP-IDF StackType_t is one byte, so the high-water mark is in bytes. */
    return (uint32_t)uxTaskGetStackHighWaterMark(NULL);
}

/* Static storage survives a retained owner after this bounded run returns. */
static onesay_rtc_smoke_t smoke;
static onesay_rtc_smoke_config_t config;
static char summary[ONESAY_RTC_SMOKE_SUMMARY_BYTES];

/* Your supervisory code may retry cleanup; serialize it with app_main. */
onesay_err_t onesay_rtc_smoke_retry_app_release(void) {
    return onesay_rtc_smoke_retry_release(&smoke);
}

void app_main(void) {
    const onesay_rtc_smoke_port_t port = {
        .wait = port_wait,
        .monotonic_us = port_monotonic_us,
        .now_unix_ms = port_now_unix_ms,
        .websocket_now = port_websocket_now,
        .heap = port_heap,
        .stack_high_water_bytes = port_stack_high_water_bytes,
    };
    (void)onesay_rtc_smoke_run(&smoke, onesay_rtc_smoke_configure, &config, &port);
    size_t length = 0U;
    /* The only smoke output: content-free states, SDK error numbers, counters
     * and measurements. Never print IDs, endpoints, credentials or results. */
    if (onesay_rtc_smoke_format_summary(&smoke.summary, summary, sizeof(summary), &length) == ONESAY_OK)
        printf("%s\n", summary);
    else printf("%s{\"schema_version\":%u,\"summary_error\":true}\n", ONESAY_RTC_SMOKE_SUMMARY_PREFIX,
        ONESAY_RTC_SMOKE_SCHEMA_VERSION);
}
