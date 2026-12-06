#include "onesay_client.h"

#include <string.h>

static void secure_zero(void *value, size_t length) {
    volatile uint8_t *bytes = (volatile uint8_t *)value;
    while (length > 0U) {
        *bytes++ = 0U;
        length--;
    }
}

onesay_err_t onesay_replay_init(
    onesay_replay_buffer_t *buffer,
    onesay_replay_slot_t *slots,
    size_t capacity
) {
    if (buffer == NULL || slots == NULL || capacity == 0U || capacity > ONESAY_MAX_REPLAY_SLOTS) return ONESAY_ERR_INVALID_ARG;
    buffer->slots = slots;
    buffer->capacity = capacity;
    buffer->head = 0U;
    buffer->count = 0U;
    buffer->has_last_sequence = false;
    buffer->last_sequence = 0U;
    return ONESAY_OK;
}

const onesay_replay_slot_t *onesay_replay_at(
    const onesay_replay_buffer_t *buffer,
    size_t index
) {
    if (buffer == NULL || index >= buffer->count) return NULL;
    return &buffer->slots[(buffer->head + index) % buffer->capacity];
}

onesay_err_t onesay_replay_push(
    onesay_replay_buffer_t *buffer,
    uint32_t sequence,
    const uint8_t *frame,
    size_t frame_length
) {
    size_t index;
    onesay_replay_slot_t *slot;
    if (buffer == NULL || frame == NULL || frame_length == 0U || frame_length > ONESAY_MAX_FRAME_BYTES) return ONESAY_ERR_INVALID_ARG;
    for (index = 0U; index < buffer->count; index++) {
        slot = &buffer->slots[(buffer->head + index) % buffer->capacity];
        if (slot->sequence == sequence) {
            if (slot->length == frame_length && memcmp(slot->bytes, frame, frame_length) == 0) return ONESAY_OK;
            return ONESAY_ERR_PROTOCOL;
        }
    }
    if (buffer->has_last_sequence && (buffer->last_sequence == UINT32_MAX || sequence != buffer->last_sequence + 1U)) return ONESAY_ERR_PROTOCOL;
    if (buffer->count == buffer->capacity) return ONESAY_ERR_BUFFER_OVERFLOW;
    slot = &buffer->slots[(buffer->head + buffer->count) % buffer->capacity];
    slot->sequence = sequence;
    slot->length = frame_length;
    memcpy(slot->bytes, frame, frame_length);
    buffer->count++;
    buffer->last_sequence = sequence;
    buffer->has_last_sequence = true;
    return ONESAY_OK;
}

onesay_err_t onesay_replay_ack(
    onesay_replay_buffer_t *buffer,
    uint32_t contiguous_sequence
) {
    if (buffer == NULL || !buffer->has_last_sequence || contiguous_sequence > buffer->last_sequence) return ONESAY_ERR_INVALID_ARG;
    while (buffer->count > 0U && buffer->slots[buffer->head].sequence <= contiguous_sequence) {
        secure_zero(&buffer->slots[buffer->head], sizeof(buffer->slots[buffer->head]));
        buffer->head = (buffer->head + 1U) % buffer->capacity;
        buffer->count--;
    }
    return ONESAY_OK;
}
