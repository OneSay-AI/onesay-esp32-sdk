#include "onesay_esp32_diagnostics.h"

#include <stdbool.h>
#include <string.h>

static bool diagnostic_character(char value, bool allow_space) {
    return (value >= 'a' && value <= 'z') ||
        (value >= 'A' && value <= 'Z') ||
        (value >= '0' && value <= '9') ||
        value == '.' || value == '_' || value == '+' || value == '-' ||
        (allow_space && value == ' ');
}

static bool copy_diagnostic_text(
    char *output,
    size_t output_capacity,
    const char *value,
    bool allow_space
) {
    size_t length = 0U;
    if (output == NULL || output_capacity == 0U || value == NULL || value[0] == '\0') return false;
    while (length < output_capacity && value[length] != '\0') {
        if (!diagnostic_character(value[length], allow_space)) return false;
        length++;
    }
    if (length == 0U || length >= output_capacity) return false;
    memcpy(output, value, length);
    output[length] = '\0';
    return true;
}

onesay_err_t onesay_client_read_diagnostics(
    const onesay_client_t *client,
    const char *firmware_version,
    onesay_device_diagnostics_t *output
) {
    uint64_t high_water_seconds;
    uint64_t high_water_remainder;
    uint64_t high_water_ms;
    if (client == NULL || !client->initialized || output == NULL) return ONESAY_ERR_INVALID_ARG;
    memset(output, 0, sizeof(*output));
    if (!copy_diagnostic_text(
            output->firmware_version,
            sizeof(output->firmware_version),
            firmware_version,
            false
        ) ||
        !copy_diagnostic_text(
            output->sdk_version,
            sizeof(output->sdk_version),
            ONESAY_ESP32_COMPONENT_VERSION,
            false
        )) {
        memset(output, 0, sizeof(*output));
        return ONESAY_ERR_INVALID_ARG;
    }
    high_water_seconds = client->audio_buffer_high_water_samples / ONESAY_ESP32_AUDIO_SAMPLE_RATE_HZ;
    high_water_remainder = client->audio_buffer_high_water_samples % ONESAY_ESP32_AUDIO_SAMPLE_RATE_HZ;
    if (high_water_seconds > UINT32_MAX / 1000U) {
        high_water_ms = UINT32_MAX;
    } else {
        high_water_ms = high_water_seconds * 1000U +
            (high_water_remainder * 1000U + ONESAY_ESP32_AUDIO_SAMPLE_RATE_HZ - 1U) /
                ONESAY_ESP32_AUDIO_SAMPLE_RATE_HZ;
    }
    output->reconnect_count = client->reconnect_count;
    output->audio_buffer_high_water_ms = high_water_ms > UINT32_MAX ? UINT32_MAX : (uint32_t)high_water_ms;
    output->dropped_frames = 0U;
    return ONESAY_OK;
}

onesay_err_t onesay_esp32_static_memory_budget(
    size_t replay_capacity,
    size_t event_capacity,
    onesay_esp32_memory_budget_t *output
) {
    size_t replay_bytes;
    size_t event_bytes;
    if (output == NULL || replay_capacity == 0U || replay_capacity > ONESAY_MAX_REPLAY_SLOTS ||
        event_capacity == 0U || event_capacity > ONESAY_MAX_EVENT_SLOTS) return ONESAY_ERR_INVALID_ARG;
    if (replay_capacity > SIZE_MAX / sizeof(onesay_replay_slot_t) ||
        event_capacity > SIZE_MAX / sizeof(onesay_event_t)) return ONESAY_ERR_INVALID_ARG;
    replay_bytes = replay_capacity * sizeof(onesay_replay_slot_t);
    event_bytes = event_capacity * sizeof(onesay_event_t);
    if (SIZE_MAX - sizeof(onesay_client_t) < replay_bytes ||
        SIZE_MAX - sizeof(onesay_client_t) - replay_bytes < event_bytes) return ONESAY_ERR_INVALID_ARG;
    output->client_control_state_bytes = sizeof(onesay_client_t);
    output->replay_storage_bytes = replay_bytes;
    output->event_queue_storage_bytes = event_bytes;
    output->total_static_storage_bytes = sizeof(onesay_client_t) + replay_bytes + event_bytes;
    return ONESAY_OK;
}
