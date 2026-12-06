#ifndef ONESAY_INTERNAL_JSON_H
#define ONESAY_INTERNAL_JSON_H

#include <stdbool.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* The caller supplies its byte bound. */
#ifndef ONESAY_JSON_TOKEN_LIMIT
#define ONESAY_JSON_TOKEN_LIMIT 96U
#endif
#ifndef ONESAY_JSON_DEPTH_LIMIT
#define ONESAY_JSON_DEPTH_LIMIT 8U
#endif

#define JSMN_STATIC
#define JSMN_STRICT
#define JSMN_PARENT_LINKS
#include "jsmn.h"

/* Borrowed view. Each parser owner supplies and clears its bounded token storage;
 * the view layout is identical across translation units with different limits. */
typedef struct {
    const char *message;
    size_t length;
    jsmntok_t *tokens;
    int count;
} onesay_json_document_t;

static inline void onesay_json_secure_zero(void *value, size_t length) {
    volatile uint8_t *bytes = (volatile uint8_t *)value;
    while (length > 0U) {
        *bytes++ = 0U;
        length--;
    }
}

static inline bool onesay_json_whitespace(char value) {
    return value == ' ' || value == '\t' || value == '\r' || value == '\n';
}

static inline bool onesay_json_token_equals(const onesay_json_document_t *document, int index, const char *expected) {
    const jsmntok_t *token;
    size_t expected_length;
    if (document == NULL || expected == NULL || index < 0 || index >= document->count) return false;
    token = &document->tokens[index];
    expected_length = strlen(expected);
    return token->type == JSMN_STRING && token->start >= 0 && token->end >= token->start &&
        (size_t)(token->end - token->start) == expected_length &&
        memcmp(document->message + token->start, expected, expected_length) == 0;
}

static inline int onesay_json_field_index(const onesay_json_document_t *document, int object_index, const char *name) {
    int index;
    int key_index = -1;
    int value_index = -1;
    if (document == NULL || name == NULL || object_index < 0 || object_index >= document->count ||
        document->tokens[object_index].type != JSMN_OBJECT) return -2;
    for (index = 0; index < document->count; index++) {
        if (document->tokens[index].parent != object_index || !onesay_json_token_equals(document, index, name)) continue;
        if (key_index >= 0 || document->tokens[index].size != 1) return -2;
        key_index = index;
    }
    if (key_index < 0) return -1;
    for (index = 0; index < document->count; index++) {
        if (document->tokens[index].parent != key_index) continue;
        if (value_index >= 0) return -2;
        value_index = index;
    }
    return value_index >= 0 ? value_index : -2;
}

static inline bool onesay_json_object_has_only_fields(
    const onesay_json_document_t *document,
    int object_index,
    const char *const *allowed,
    size_t allowed_count
) {
    int index;
    size_t allowed_index;
    if (document == NULL || object_index < 0 || object_index >= document->count ||
        document->tokens[object_index].type != JSMN_OBJECT) return false;
    for (index = 0; index < document->count; index++) {
        bool matched = false;
        if (document->tokens[index].parent != object_index) continue;
        if (document->tokens[index].type != JSMN_STRING) return false;
        for (allowed_index = 0U; allowed_index < allowed_count; allowed_index++) {
            if (onesay_json_token_equals(document, index, allowed[allowed_index])) {
                matched = true;
                break;
            }
        }
        if (!matched || document->tokens[index].size != 1) return false;
    }
    for (allowed_index = 0U; allowed_index < allowed_count; allowed_index++) {
        if (onesay_json_field_index(document, object_index, allowed[allowed_index]) == -2) return false;
    }
    return true;
}

static inline int onesay_json_hex_value(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    return -1;
}

static inline bool onesay_json_append_codepoint(char *output, size_t capacity, size_t *length, uint32_t codepoint) {
    size_t required;
    if (output == NULL || length == NULL || codepoint == 0U || codepoint > 0x10ffffU ||
        (codepoint >= 0xd800U && codepoint <= 0xdfffU)) return false;
    required = codepoint <= 0x7fU ? 1U : codepoint <= 0x7ffU ? 2U : codepoint <= 0xffffU ? 3U : 4U;
    if (*length > capacity || required >= capacity - *length) return false;
    if (required == 1U) {
        output[(*length)++] = (char)codepoint;
    } else if (required == 2U) {
        output[(*length)++] = (char)(0xc0U | (codepoint >> 6U));
        output[(*length)++] = (char)(0x80U | (codepoint & 0x3fU));
    } else if (required == 3U) {
        output[(*length)++] = (char)(0xe0U | (codepoint >> 12U));
        output[(*length)++] = (char)(0x80U | ((codepoint >> 6U) & 0x3fU));
        output[(*length)++] = (char)(0x80U | (codepoint & 0x3fU));
    } else {
        output[(*length)++] = (char)(0xf0U | (codepoint >> 18U));
        output[(*length)++] = (char)(0x80U | ((codepoint >> 12U) & 0x3fU));
        output[(*length)++] = (char)(0x80U | ((codepoint >> 6U) & 0x3fU));
        output[(*length)++] = (char)(0x80U | (codepoint & 0x3fU));
    }
    return true;
}

static inline bool onesay_json_append_raw_utf8(
    const char *input,
    size_t remaining,
    size_t *consumed,
    char *output,
    size_t capacity,
    size_t *length
) {
    const uint8_t first = (uint8_t)input[0];
    uint32_t codepoint;
    size_t bytes;
    size_t index;
    if (first < 0x80U) {
        if (first < 0x20U || first == 0U) return false;
        codepoint = first;
        bytes = 1U;
    } else if (first >= 0xc2U && first <= 0xdfU) {
        codepoint = first & 0x1fU;
        bytes = 2U;
    } else if (first >= 0xe0U && first <= 0xefU) {
        codepoint = first & 0x0fU;
        bytes = 3U;
    } else if (first >= 0xf0U && first <= 0xf4U) {
        codepoint = first & 0x07U;
        bytes = 4U;
    } else {
        return false;
    }
    if (bytes > remaining) return false;
    for (index = 1U; index < bytes; index++) {
        const uint8_t value = (uint8_t)input[index];
        if ((value & 0xc0U) != 0x80U) return false;
        codepoint = (codepoint << 6U) | (value & 0x3fU);
    }
    if ((bytes == 3U && codepoint < 0x800U) || (bytes == 4U && codepoint < 0x10000U) ||
        codepoint > 0x10ffffU || (codepoint >= 0xd800U && codepoint <= 0xdfffU)) return false;
    if (!onesay_json_append_codepoint(output, capacity, length, codepoint)) return false;
    *consumed = bytes;
    return true;
}

static inline bool onesay_json_copy_json_string(
    const onesay_json_document_t *document,
    int index,
    char *output,
    size_t capacity,
    size_t *output_length
) {
    const jsmntok_t *token;
    size_t input_index;
    size_t length = 0U;
    if (document == NULL || output == NULL || output_length == NULL || capacity == 0U ||
        index < 0 || index >= document->count) return false;
    token = &document->tokens[index];
    if (token->type != JSMN_STRING || token->start < 0 || token->end < token->start) return false;
    for (input_index = (size_t)token->start; input_index < (size_t)token->end;) {
        const uint8_t value = (uint8_t)document->message[input_index];
        if (value == '\\') {
            uint32_t codepoint;
            int digit;
            size_t hex_index;
            if (++input_index >= (size_t)token->end) return false;
            switch (document->message[input_index]) {
                case '"': codepoint = '"'; input_index++; break;
                case '\\': codepoint = '\\'; input_index++; break;
                case '/': codepoint = '/'; input_index++; break;
                case 'b': codepoint = '\b'; input_index++; break;
                case 'f': codepoint = '\f'; input_index++; break;
                case 'n': codepoint = '\n'; input_index++; break;
                case 'r': codepoint = '\r'; input_index++; break;
                case 't': codepoint = '\t'; input_index++; break;
                case 'u':
                    if ((size_t)token->end - input_index < 5U) return false;
                    codepoint = 0U;
                    for (hex_index = 1U; hex_index <= 4U; hex_index++) {
                        digit = onesay_json_hex_value(document->message[input_index + hex_index]);
                        if (digit < 0) return false;
                        codepoint = (codepoint << 4U) | (uint32_t)digit;
                    }
                    input_index += 5U;
                    if (codepoint >= 0xd800U && codepoint <= 0xdbffU) {
                        uint32_t low = 0U;
                        if ((size_t)token->end - input_index < 6U || document->message[input_index] != '\\' ||
                            document->message[input_index + 1U] != 'u') return false;
                        for (hex_index = 2U; hex_index <= 5U; hex_index++) {
                            digit = onesay_json_hex_value(document->message[input_index + hex_index]);
                            if (digit < 0) return false;
                            low = (low << 4U) | (uint32_t)digit;
                        }
                        if (low < 0xdc00U || low > 0xdfffU) return false;
                        codepoint = 0x10000U + ((codepoint - 0xd800U) << 10U) + (low - 0xdc00U);
                        input_index += 6U;
                    } else if (codepoint >= 0xdc00U && codepoint <= 0xdfffU) {
                        return false;
                    }
                    break;
                default:
                    return false;
            }
            if (!onesay_json_append_codepoint(output, capacity, &length, codepoint)) return false;
        } else {
            size_t consumed = 0U;
            if (!onesay_json_append_raw_utf8(
                    document->message + input_index,
                    (size_t)token->end - input_index,
                    &consumed,
                    output,
                    capacity,
                    &length
                )) return false;
            input_index += consumed;
        }
    }
    output[length] = '\0';
    *output_length = length;
    return true;
}

static inline size_t onesay_json_utf8_codepoint_count(const char *value, size_t length) {
    size_t count = 0U;
    size_t index;
    for (index = 0U; index < length; index++) {
        if (((uint8_t)value[index] & 0xc0U) != 0x80U) count++;
    }
    return count;
}

static inline bool onesay_json_parse_uint64(const onesay_json_document_t *document, int index, uint64_t *output) {
    const jsmntok_t *token;
    size_t cursor;
    uint64_t value = 0U;
    if (document == NULL || output == NULL || index < 0 || index >= document->count) return false;
    token = &document->tokens[index];
    if (token->type != JSMN_PRIMITIVE || token->start < 0 || token->end <= token->start) return false;
    if (document->message[token->start] == '0' && token->end - token->start != 1) return false;
    for (cursor = (size_t)token->start; cursor < (size_t)token->end; cursor++) {
        const char character = document->message[cursor];
        const uint8_t digit = (uint8_t)(character - '0');
        if (character < '0' || character > '9' || value > (UINT64_MAX - digit) / 10U) return false;
        value = value * 10U + digit;
    }
    *output = value;
    return true;
}

static inline bool onesay_json_parse_bool(const onesay_json_document_t *document, int index, bool *output) {
    const jsmntok_t *token;
    if (document == NULL || output == NULL || index < 0 || index >= document->count) return false;
    token = &document->tokens[index];
    if (token->type != JSMN_PRIMITIVE || token->start < 0 || token->end < token->start) return false;
    if (token->end - token->start == 4 && memcmp(document->message + token->start, "true", 4U) == 0) {
        *output = true;
        return true;
    }
    if (token->end - token->start == 5 && memcmp(document->message + token->start, "false", 5U) == 0) {
        *output = false;
        return true;
    }
    return false;
}

static inline bool onesay_json_valid_resource_id(const char *value, const char *prefix) {
    size_t prefix_length;
    size_t index;
    if (value == NULL || prefix == NULL) return false;
    prefix_length = strlen(prefix);
    if (strlen(value) != prefix_length + 26U || memcmp(value, prefix, prefix_length) != 0) return false;
    if (value[prefix_length] < '0' || value[prefix_length] > '7') return false;
    for (index = prefix_length; index < prefix_length + 26U; index++) {
        const char character = value[index];
        if (!((character >= '0' && character <= '9') || (character >= 'A' && character <= 'H') ||
            (character >= 'J' && character <= 'K') || (character >= 'M' && character <= 'N') ||
            (character >= 'P' && character <= 'T') ||
            (character >= 'V' && character <= 'Z'))) return false;
    }
    return true;
}


static inline bool onesay_json_copy_small_string_field(
    const onesay_json_document_t *document,
    int object_index,
    const char *field,
    char *output,
    size_t capacity,
    size_t *length
) {
    const int index = onesay_json_field_index(document, object_index, field);
    return index >= 0 && onesay_json_copy_json_string(document, index, output, capacity, length);
}


static inline int onesay_json_timestamp_number(const char *value, size_t offset, size_t count) {
    size_t index;
    int result = 0;
    for (index = 0U; index < count; index++) {
        char digit = value[offset + index];
        if (digit < '0' || digit > '9') return -1;
        result = result * 10 + (digit - '0');
    }
    return result;
}

static inline bool onesay_json_valid_timestamp(const char *value, size_t length) {
    int year, month, day, hour, minute, second, offset = 0, utc_minute;
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    size_t index = 19U;
    if (length < 20U || length >= 40U || value[4] != '-' || value[7] != '-' ||
        (value[10] != 'T' && value[10] != 't') || value[13] != ':' || value[16] != ':') return false;
    year = onesay_json_timestamp_number(value, 0U, 4U); month = onesay_json_timestamp_number(value, 5U, 2U);
    day = onesay_json_timestamp_number(value, 8U, 2U); hour = onesay_json_timestamp_number(value, 11U, 2U);
    minute = onesay_json_timestamp_number(value, 14U, 2U); second = onesay_json_timestamp_number(value, 17U, 2U);
    if (year < 0 || month < 1 || month > 12 || day < 1 || hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 || second < 0 || second > 60) return false;
    if (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) days[1] = 29;
    if (day > days[month - 1]) return false;
    if (value[index] == '.') {
        size_t start = ++index;
        while (index < length && value[index] >= '0' && value[index] <= '9') index++;
        if (index == start || index == length) return false;
    }
    if (value[index] == 'Z' || value[index] == 'z') {
        if (index + 1U != length) return false;
    } else {
        int offset_hour, offset_minute;
        if (length - index != 6U || (value[index] != '+' && value[index] != '-') || value[index + 3U] != ':') return false;
        offset_hour = onesay_json_timestamp_number(value, index + 1U, 2U);
        offset_minute = onesay_json_timestamp_number(value, index + 4U, 2U);
        if (offset_hour < 0 || offset_hour > 23 || offset_minute < 0 || offset_minute > 59) return false;
        offset = (offset_hour * 60 + offset_minute) * (value[index] == '-' ? -1 : 1);
    }
    // A syntactically possible leap second lies at UTC month-end, 23:59.
    // This does not attest that a leap second was announced for that date.
    utc_minute = hour * 60 + minute - offset;
    return second < 60 || (utc_minute == 1439 && day == days[month - 1]) || (utc_minute == -1 && day == 1);
}


static inline size_t onesay_json_skip_space(const onesay_json_document_t *document, size_t cursor) {
    while (cursor < document->length && onesay_json_whitespace(document->message[cursor])) cursor++;
    return cursor;
}

static inline bool onesay_json_primitive_grammar(const char *value, size_t length) {
    size_t cursor = 0U, start;
    if ((length == 4U && (memcmp(value, "true", 4U) == 0 || memcmp(value, "null", 4U) == 0)) ||
        (length == 5U && memcmp(value, "false", 5U) == 0)) return true;
    if (length == 0U) return false;
    if (value[cursor] == '-' && ++cursor == length) return false;
    if (value[cursor] == '0') {
        cursor++;
    } else {
        if (value[cursor] < '1' || value[cursor] > '9') return false;
        while (cursor < length && value[cursor] >= '0' && value[cursor] <= '9') cursor++;
    }
    if (cursor < length && value[cursor] == '.') {
        start = ++cursor;
        while (cursor < length && value[cursor] >= '0' && value[cursor] <= '9') cursor++;
        if (cursor == start) return false;
    }
    if (cursor < length && (value[cursor] == 'e' || value[cursor] == 'E')) {
        cursor++;
        if (cursor < length && (value[cursor] == '+' || value[cursor] == '-')) cursor++;
        start = cursor;
        while (cursor < length && value[cursor] >= '0' && value[cursor] <= '9') cursor++;
        if (cursor == start) return false;
    }
    return cursor == length;
}

/* Check the punctuation between tokenizer spans without allocating another tree.
 * jsmn's strict mode alone accepts missing separators and trailing commas. */
static inline bool onesay_json_value_grammar(
    const onesay_json_document_t *document, int index, unsigned int depth, int *next, size_t *end
) {
    const jsmntok_t *token;
    bool object;
    char open, close;
    size_t cursor;
    int child;
    if (index < 0 || index >= document->count || depth > ONESAY_JSON_DEPTH_LIMIT) return false;
    token = &document->tokens[index];
    if (token->start < 0 || token->end < token->start || (size_t)token->end > document->length) return false;
    if (token->type == JSMN_STRING) {
        if (token->start == 0 || (size_t)token->end >= document->length ||
            document->message[token->start - 1] != '"' || document->message[token->end] != '"') return false;
        *next = index + 1;
        *end = (size_t)token->end + 1U;
        return true;
    }
    if (token->type == JSMN_PRIMITIVE) {
        if (!onesay_json_primitive_grammar(document->message + token->start, (size_t)(token->end - token->start))) return false;
        *next = index + 1;
        *end = (size_t)token->end;
        return true;
    }
    object = token->type == JSMN_OBJECT;
    if (!object && token->type != JSMN_ARRAY) return false;
    open = object ? '{' : '[';
    close = object ? '}' : ']';
    if ((size_t)token->start >= document->length || document->message[token->start] != open) return false;
    cursor = onesay_json_skip_space(document, (size_t)token->start + 1U);
    child = index + 1;
    if (cursor < document->length && document->message[cursor] == close) {
        cursor++;
        if (cursor != (size_t)token->end) return false;
        *next = child;
        *end = cursor;
        return true;
    }
    for (;;) {
        int parent = index;
        const jsmntok_t *value;
        size_t value_start;
        if (object) {
            if (child >= document->count || document->tokens[child].type != JSMN_STRING ||
                document->tokens[child].parent != index || document->tokens[child].start <= 0 ||
                cursor != (size_t)document->tokens[child].start - 1U) return false;
            parent = child;
            cursor = onesay_json_skip_space(document, (size_t)document->tokens[child].end + 1U);
            child++;
            if (cursor >= document->length || document->message[cursor++] != ':') return false;
            cursor = onesay_json_skip_space(document, cursor);
        }
        if (child >= document->count || document->tokens[child].parent != parent) return false;
        value = &document->tokens[child];
        if (value->start < 0 || (value->type == JSMN_STRING && value->start == 0)) return false;
        value_start = (size_t)value->start - (value->type == JSMN_STRING ? 1U : 0U);
        if (cursor != value_start || !onesay_json_value_grammar(document, child, depth + 1U, &child, &cursor)) return false;
        cursor = onesay_json_skip_space(document, cursor);
        if (cursor >= document->length) return false;
        if (document->message[cursor] == close) {
            cursor++;
            if (cursor != (size_t)token->end) return false;
            *next = child;
            *end = cursor;
            return true;
        }
        if (document->message[cursor++] != ',') return false;
        cursor = onesay_json_skip_space(document, cursor);
        if (cursor >= document->length || document->message[cursor] == close) return false;
    }
}

/* Shared grammar admission. Object message owners retain parse_document below;
 * named scalar contract types may use parse_value_document and their schema. */
static inline bool onesay_json_parse_value_document(const char *message, size_t length, size_t byte_limit, onesay_json_document_t *document, jsmntok_t *tokens, size_t token_capacity) {
    jsmn_parser parser;
    size_t first = 0U;
    size_t last = length;
    int index, next = 0;
    size_t grammar_end = 0U;
    if (message == NULL || document == NULL || tokens == NULL || token_capacity == 0U ||
        token_capacity > ONESAY_JSON_TOKEN_LIMIT || token_capacity > INT_MAX || length == 0U || length > byte_limit || length > INT_MAX ||
        memchr(message, '\0', length) != NULL) return false;
    memset(document, 0, sizeof(*document));
    document->tokens = tokens;
    document->message = message;
    document->length = length;
    jsmn_init(&parser);
    document->count = jsmn_parse(&parser, message, length, document->tokens, (unsigned int)token_capacity);
    if (document->count <= 0) return false;
    if (!onesay_json_value_grammar(document, 0, 1U, &next, &grammar_end) || next != document->count ||
        onesay_json_skip_space(document, grammar_end) != length) return false;
    while (first < length && onesay_json_whitespace(message[first])) first++;
    while (last > first && onesay_json_whitespace(message[last - 1U])) last--;
    if ((size_t)document->tokens[0].start - (document->tokens[0].type == JSMN_STRING ? 1U : 0U) != first ||
        (size_t)document->tokens[0].end + (document->tokens[0].type == JSMN_STRING ? 1U : 0U) != last) return false;
    for (index = 0; index < document->count; index++) {
        unsigned int depth = 1U;
        int parent = document->tokens[index].parent;
        while (parent >= 0) {
            if (++depth > ONESAY_JSON_DEPTH_LIMIT || parent >= document->count) return false;
            parent = document->tokens[parent].parent;
        }
    }
    return true;
}

static inline bool onesay_json_parse_document(const char *message, size_t length, size_t byte_limit, onesay_json_document_t *document, jsmntok_t *tokens, size_t token_capacity) {
    return onesay_json_parse_value_document(message, length, byte_limit, document, tokens, token_capacity) && document->tokens[0].type == JSMN_OBJECT;
}


#endif
