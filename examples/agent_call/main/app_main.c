#include "agent_call.h"

#include <stdio.h>
#include <sys/time.h>
#include <time.h>

#include "esp_heap_caps.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#if !CONFIG_ONESAY_RTC_ENABLED
#error "agent_call requires CONFIG_ONESAY_RTC_ENABLED: load components/onesay/sdkconfig.rtc.defaults first"
#endif

/* Board-agnostic ESP-IDF system services only, as in rtc_smoke: no GPIO, I2S, codec, BSP, AEC, Wi-Fi, NVS or LiveKit call.
 * The microphone with echo cancellation, the speaker, network, trusted UTC and the bearer are your firmware's, established before
 * onesay_agent_call_configure returns OK. */
static onesay_err_t port_wait(void *context, uint32_t delay_ms) {
    (void)context;
    const TickType_t ticks = pdMS_TO_TICKS(delay_ms);
    vTaskDelay(ticks > 0U ? ticks : 1U);
    return ONESAY_OK;
}

/* The hardware random source for the start waits' jitter, as LiveKit's backoff_ms_for_attempt. */
static uint32_t port_random_u32(void *context) {
    (void)context;
    return esp_random();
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

static void port_heap(void *context, onesay_agent_call_heap_t *output) {
    (void)context;
    const uint32_t internal = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    output->free_internal = (uint32_t)heap_caps_get_free_size(internal);
    output->free_spiram = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    output->minimum_free_internal = (uint32_t)heap_caps_get_minimum_free_size(internal);
    output->largest_internal_block = (uint32_t)heap_caps_get_largest_free_block(internal);
}

/* One console line (the device-initiated call's start and report lines), flushed at once. */
static void port_print_line(void *context, const char *line) {
    (void)context;
    printf("%s\n", line);
    fflush(stdout);
}

static uint32_t port_stack_high_water_bytes(void *context) {
    (void)context;
    /* ESP-IDF StackType_t is one byte, so the high-water mark is in bytes. */
    return (uint32_t)uxTaskGetStackHighWaterMark(NULL);
}

/* Static storage survives a retained owner after this bounded run returns. */
static onesay_agent_call_t call;
static onesay_agent_call_config_t config;
static char summary[ONESAY_AGENT_CALL_SUMMARY_BYTES];

/* Your supervisory code may retry cleanup; serialize it with app_main. */
onesay_err_t onesay_agent_call_retry_app_release(void) {
    return onesay_agent_call_retry_release(&call);
}

/* Your firmware's voice detection or button, from a task that runs during the call. One atomic store; ignored unless the Agent renders. */
void onesay_agent_call_mark_app_barge_in(void) {
    onesay_agent_call_mark_barge_in(&call);
}

void app_main(void) {
    const onesay_agent_call_port_t port = {
        .wait = port_wait,
        .monotonic_us = port_monotonic_us,
        .now_unix_ms = port_now_unix_ms,
        .heap = port_heap,
        .stack_high_water_bytes = port_stack_high_water_bytes,
        .print_line = port_print_line,
        .random_u32 = port_random_u32,
    };
    /* One call and its summary, then the next call each time your firmware's hook returns true (the
     * BOX-3 board waits for its BOOT button). No reset between calls. */
    for (;;) {
        (void)onesay_agent_call_run(&call, onesay_agent_call_configure, &config, &port);
        size_t length = 0U;
        /* The only output: content-free states, SDK error numbers, public error codes, counters and measurements. Never print
         * IDs, endpoints, credentials or audio. */
        if (onesay_agent_call_format_summary(&call.summary, summary, sizeof(summary), &length) == ONESAY_OK)
            printf("%s\n", summary);
        else printf("%s{\"schema_version\":%u,\"summary_error\":true}\n", ONESAY_AGENT_CALL_SUMMARY_PREFIX,
            ONESAY_AGENT_CALL_SCHEMA_VERSION);
        fflush(stdout);
        /* A retained owner is never reused: one bounded cleanup first; if it stays retained, app_main ends here. */
        if (call.summary.retained && (onesay_agent_call_retry_release(&call) != ONESAY_OK || call.summary.retained)) return;
        if (!onesay_agent_call_wait_next_call()) return;
    }
}
