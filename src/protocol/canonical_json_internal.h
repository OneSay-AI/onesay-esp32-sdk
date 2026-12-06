/* Generated from canonical specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_INTERNAL_CANONICAL_JSON_H
#define ONESAY_INTERNAL_CANONICAL_JSON_H
#include "json.h"
/* The canonical string, integer and stream rules.
 * Counted spans additionally preserve embedded NUL in non-wire hash inputs. */
typedef struct {
    void *context;
    /* Consume each span synchronously; it may reference temporary storage. */
    bool (*write)(void *context, const char *bytes, size_t length);
} cc_writer;

static inline bool cc_put(cc_writer *writer, const char *bytes, size_t length) {
    return writer != NULL && writer->write != NULL &&
        (length == 0U || writer->write(writer->context, bytes, length));
}

static inline bool cc_length(const char *value, size_t capacity, size_t *length) {
    const char *end;
    if (value == NULL || length == NULL || capacity == 0U) return false;
    end = (const char *)memchr(value, 0, capacity);
    if (end == NULL) return false;
    *length = (size_t)(end - value);
    return true;
}

/* The existing strict UTF-8 primitive is also used by provisioning_body.
 * Unlike provisioning codes, Consent uses short control escapes,
 * HTML metacharacter and U+2028/U+2029 escapes as required by its digest. */
static inline bool cc_string_span(cc_writer *writer, const char *value, size_t length) {
    static const char hex[] = "0123456789abcdef";
    size_t cursor = 0U, span = 0U;
    if (value == NULL || !cc_put(writer, "\"", 1U)) return false;
    while (cursor < length) {
        const uint8_t byte = (uint8_t)value[cursor];
        char escape[6]; size_t escape_length = 0U, consumed = 1U;
        if (byte == '"' || byte == '\\') { escape[0] = '\\'; escape[1] = (char)byte; escape_length = 2U; }
        else if (byte < 0x20U || byte == '<' || byte == '>' || byte == '&') {
            char short_escape = 0;
            switch (byte) {
                case 8: short_escape = 'b'; break;
                case 9: short_escape = 't'; break;
                case 10: short_escape = 'n'; break;
                case 12: short_escape = 'f'; break;
                case 13: short_escape = 'r'; break;
                default: break;
            }
            escape[0] = '\\';
            if (short_escape) { escape[1] = short_escape; escape_length = 2U; }
            else { escape[1] = 'u'; escape[2] = '0'; escape[3] = '0'; escape[4] = hex[byte >> 4U]; escape[5] = hex[byte & 15U]; escape_length = 6U; }
        } else if (length - cursor >= 3U && byte == 0xe2U && (uint8_t)value[cursor + 1U] == 0x80U &&
            ((uint8_t)value[cursor + 2U] == 0xa8U || (uint8_t)value[cursor + 2U] == 0xa9U)) {
            memcpy(escape, (uint8_t)value[cursor + 2U] == 0xa8U ? "\\u2028" : "\\u2029", 6U);
            consumed = 3U; escape_length = 6U;
        } else {
            char validated[5]; size_t used = 0U;
            if (!onesay_json_append_raw_utf8(value + cursor, length - cursor, &consumed, validated, sizeof(validated), &used)) return false;
        }
        if (escape_length > 0U) {
            if (!cc_put(writer, value + span, cursor - span) || !cc_put(writer, escape, escape_length)) return false;
            span = cursor + consumed;
        }
        cursor += consumed;
    }
    return cc_put(writer, value + span, length - span) && cc_put(writer, "\"", 1U);
}

static inline bool cc_string(cc_writer *writer, const char *value, size_t capacity) {
    size_t length;
    return cc_length(value, capacity, &length) && cc_string_span(writer, value, length);
}

static inline bool cc_integer(cc_writer *writer, int64_t number) {
    char digits[20]; size_t cursor = sizeof(digits); uint64_t value;
    if (number < 0) return false;
    value = (uint64_t)number;
    do { digits[--cursor] = (char)('0' + value % 10U); value /= 10U; } while (value > 0U);
    return cc_put(writer, digits + cursor, sizeof(digits) - cursor);
}
#endif
