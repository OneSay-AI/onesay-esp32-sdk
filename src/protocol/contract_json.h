#ifndef ONESAY_INTERNAL_CONTRACT_JSON_H
#define ONESAY_INTERNAL_CONTRACT_JSON_H
/* Shared decoded-field helpers extracted from the AppSession strict consumer.
 * Caller configures AW_STRING_CAPACITY and the existing JSON token/depth limits.
 * These helpers validate wire representation only, never caller authority. */
#include "json.h"
#ifndef AW_STRING_CAPACITY
#error AW_STRING_CAPACITY must be bounded by the calling contract
#endif
static bool aw_null(const onesay_json_document_t *d, int index) {
    const jsmntok_t *t = &d->tokens[index];
    return t->type == JSMN_PRIMITIVE && t->end - t->start == 4 && memcmp(d->message + t->start, "null", 4U) == 0;
}
static bool aw_string(const onesay_json_document_t *d, int index, char *out, size_t capacity) {
    size_t length = 0U;
    return onesay_json_copy_json_string(d, index, out, capacity, &length);
}
static bool aw_string_is(const onesay_json_document_t *d, int index, const char *expected) {
    char value[AW_STRING_CAPACITY];
    return aw_string(d, index, value, sizeof(value)) && strcmp(value, expected) == 0;
}
/* Compare decoded names. The original raw-name helper intentionally remains
 * unchanged for its existing consumers. -2 means malformed or duplicate. */
static int aw_field(const onesay_json_document_t *d, int index, const char *name) {
    int cursor, found = -1;
    for (cursor = index + 1; cursor < d->count; cursor++) {
        char decoded[AW_STRING_CAPACITY];
        if (d->tokens[cursor].parent != index) continue;
        if (d->tokens[cursor].size != 1 || !aw_string(d, cursor, decoded, sizeof(decoded))) return -2;
        if (strcmp(decoded, name) != 0) continue;
        if (found != -1 || cursor + 1 >= d->count || d->tokens[cursor + 1].parent != cursor) return -2;
        found = cursor + 1;
    }
    return found;
}
static bool aw_fields(const onesay_json_document_t *d, int index, const char *const *names, size_t count) {
    int cursor;
    size_t field;
    for (cursor = index + 1; cursor < d->count; cursor++) {
        char decoded[AW_STRING_CAPACITY];
        bool matched = false;
        if (d->tokens[cursor].parent != index) continue;
        if (!aw_string(d, cursor, decoded, sizeof(decoded))) return false;
        for (field = 0U; field < count; field++) if (strcmp(decoded, names[field]) == 0) { matched = true; break; }
        if (!matched || aw_field(d, index, decoded) < 0) return false;
    }
    return true;
}
static bool aw_equal(const onesay_json_document_t *d, int left, int right) {
    const jsmntok_t *a = &d->tokens[left], *b = &d->tokens[right];
    int cursor, other;
    if (a->type != b->type || a->size != b->size) return false;
    if (a->type == JSMN_STRING) {
        char av[AW_STRING_CAPACITY], bv[AW_STRING_CAPACITY];
        return aw_string(d, left, av, sizeof(av)) && aw_string(d, right, bv, sizeof(bv)) && strcmp(av, bv) == 0;
    }
    if (a->type == JSMN_PRIMITIVE) return a->end - a->start == b->end - b->start && memcmp(d->message + a->start, d->message + b->start, (size_t)(a->end - a->start)) == 0;
    other = right + 1;
    for (cursor = left + 1; cursor < d->count; cursor++) {
        if (d->tokens[cursor].parent != left) continue;
        if (a->type == JSMN_OBJECT) {
            char key[AW_STRING_CAPACITY];
            int value;
            if (!aw_string(d, cursor, key, sizeof(key))) return false;
            value = aw_field(d, right, key);
            if (value < 0 || !aw_equal(d, cursor + 1, value)) return false;
        } else {
            while (other < d->count && d->tokens[other].parent != right) other++;
            if (other >= d->count || !aw_equal(d, cursor, other++)) return false;
        }
    }
    return true;
}
static bool aw_digest(const char *value) {
    size_t index;
    if (strlen(value) != 64U) return false;
    for (index = 0U; index < 64U; index++) if (!((value[index] >= '0' && value[index] <= '9') || (value[index] >= 'a' && value[index] <= 'f'))) return false;
    return true;
}
static bool aw_timestamp(const char *value) {
    size_t length = strlen(value);
    if (length < 20U || length > 30U || value[10] != 'T' || value[length - 1U] != 'Z' || value[17] > '5') return false;
    return onesay_json_valid_timestamp(value, length);
}
static inline bool aw_value_document(const char *wire, size_t length, size_t limit, onesay_json_document_t *d, jsmntok_t *tokens, size_t token_capacity) {
    int index;
    if (!onesay_json_parse_value_document(wire, length, limit, d, tokens, token_capacity)) return false;
    for (index = 0; index < d->count; index++) {
        if (d->tokens[index].type == JSMN_STRING) {
            char text[AW_STRING_CAPACITY];
            if (!aw_string(d, index, text, sizeof(text))) return false;
        } else if (d->tokens[index].type == JSMN_PRIMITIVE) {
            bool boolean;
            uint64_t integer;
            if (!aw_null(d, index) && !onesay_json_parse_bool(d, index, &boolean) &&
                (!onesay_json_parse_uint64(d, index, &integer) || integer > INT64_MAX)) return false;
        }
    }
    return true;
}

static inline bool aw_document(const char *wire, size_t length, size_t limit, onesay_json_document_t *d, jsmntok_t *tokens, size_t token_capacity) {
    return aw_value_document(wire, length, limit, d, tokens, token_capacity) && d->tokens[0].type == JSMN_OBJECT;
}

#endif
