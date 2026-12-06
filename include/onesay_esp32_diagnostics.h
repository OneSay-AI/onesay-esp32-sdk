#ifndef ONESAY_ESP32_DIAGNOSTICS_H
#define ONESAY_ESP32_DIAGNOSTICS_H

#include <stddef.h>
#include <stdint.h>

#include "onesay_client.h"

#define ONESAY_ESP32_DIAGNOSTIC_VERSION_BYTES 32U

typedef struct {
    char firmware_version[ONESAY_ESP32_DIAGNOSTIC_VERSION_BYTES];
    char sdk_version[ONESAY_ESP32_DIAGNOSTIC_VERSION_BYTES];
    uint32_t reconnect_count;
    uint32_t audio_buffer_high_water_ms;
    uint32_t dropped_frames;
} onesay_device_diagnostics_t;

typedef struct {
    size_t client_control_state_bytes;
    size_t replay_storage_bytes;
    size_t event_queue_storage_bytes;
    size_t total_static_storage_bytes;
} onesay_esp32_memory_budget_t;

onesay_err_t onesay_client_read_diagnostics(
    const onesay_client_t *client,
    const char *firmware_version,
    onesay_device_diagnostics_t *output
);

onesay_err_t onesay_esp32_static_memory_budget(
    size_t replay_capacity,
    size_t event_capacity,
    onesay_esp32_memory_budget_t *output
);

#endif
