#include "onesay_client.h"

#include <string.h>

static void write_be16(uint8_t *destination, uint16_t value) {
    destination[0] = (uint8_t)(value >> 8U);
    destination[1] = (uint8_t)value;
}

static void write_be32(uint8_t *destination, uint32_t value) {
    destination[0] = (uint8_t)(value >> 24U);
    destination[1] = (uint8_t)(value >> 16U);
    destination[2] = (uint8_t)(value >> 8U);
    destination[3] = (uint8_t)value;
}

static void write_be64(uint8_t *destination, uint64_t value) {
    write_be32(destination, (uint32_t)(value >> 32U));
    write_be32(destination + 4, (uint32_t)value);
}

onesay_err_t onesay_encode_audio_frame(
    uint8_t *output,
    size_t output_capacity,
    uint32_t stream_handle,
    uint32_t sequence,
    uint64_t sample_start,
    uint16_t flags,
    const uint8_t *pcm_s16le,
    uint32_t sample_count,
    size_t *output_length
) {
    const size_t payload_length = (size_t)sample_count * 2U;
    const size_t frame_length = ONESAY_BINARY_AUDIO_HEADER_BYTES + payload_length;
    if (output == NULL || pcm_s16le == NULL || output_length == NULL || sample_count == 0U) return ONESAY_ERR_INVALID_ARG;
    /* Canonical OSAF v1 allows only final (bit 0) and retransmit (bit 1). */
    if ((flags & (uint16_t)~ONESAY_BINARY_AUDIO_FLAGS_KNOWN_MASK) != 0U) return ONESAY_ERR_INVALID_ARG;
    if (sample_count > ONESAY_BINARY_AUDIO_MAX_SAMPLES || payload_length > ONESAY_BINARY_AUDIO_MAX_PAYLOAD_BYTES) return ONESAY_ERR_AUDIO_FORMAT;
    if (output_capacity < frame_length) return ONESAY_ERR_NO_MEMORY;
    output[0] = 'O'; output[1] = 'S'; output[2] = 'A'; output[3] = 'F';
    output[4] = 1U;
    output[5] = 1U;
    write_be16(output + 6, flags);
    write_be32(output + 8, stream_handle);
    write_be32(output + 12, sequence);
    write_be64(output + 16, sample_start);
    write_be32(output + 24, sample_count);
    write_be32(output + 28, (uint32_t)payload_length);
    memcpy(output + ONESAY_BINARY_AUDIO_HEADER_BYTES, pcm_s16le, payload_length);
    *output_length = frame_length;
    return ONESAY_OK;
}
