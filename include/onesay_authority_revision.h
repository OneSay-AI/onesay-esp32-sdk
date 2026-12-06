/* Generated from canonical specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_AUTHORITY_REVISION_H
#define ONESAY_AUTHORITY_REVISION_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#define ONESAY_AUTHORITY_REVISION_SPEC_SHA256 "b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7"
#define ONESAY_AUTHORITY_REVISION_MAX "9223372036854775807"
#define ONESAY_AUTHORITY_REVISION_DIGITS 19U
typedef struct { char decimal[ONESAY_AUTHORITY_REVISION_DIGITS + 1U]; } onesay_authority_revision_t;
/* Validate a decoded JSON string with its exact byte length, never a number. */
static inline bool onesay_authority_revision_valid(const char *value, size_t length) {
    if (value == NULL || length == 0U || length > ONESAY_AUTHORITY_REVISION_DIGITS || value[0] < '1' || value[0] > '9') return false;
    for (size_t i = 1U; i < length; i++) if (value[i] < '0' || value[i] > '9') return false;
    return length < ONESAY_AUTHORITY_REVISION_DIGITS || memcmp(value, ONESAY_AUTHORITY_REVISION_MAX, length) <= 0;
}
/* Stage before assignment: invalid output is empty and aliased input is safe. */
static inline bool onesay_authority_revision_parse(const char *value, size_t length, onesay_authority_revision_t *output) {
    onesay_authority_revision_t candidate = {{0}};
    bool valid;
    if (output == NULL) return false;
    valid = onesay_authority_revision_valid(value, length);
    if (valid) memcpy(candidate.decimal, value, length);
    *output = candidate;
    return valid;
}
static inline bool onesay_authority_revision_compare(const onesay_authority_revision_t *left, const onesay_authority_revision_t *right, int *order) {
    const char *a_end, *b_end;
    size_t a_length, b_length;
    int compared;
    if (order == NULL) return false;
    *order = 0;
    if (left == NULL || right == NULL) return false;
    a_end = (const char *)memchr(left->decimal, 0, sizeof(left->decimal));
    b_end = (const char *)memchr(right->decimal, 0, sizeof(right->decimal));
    if (a_end == NULL || b_end == NULL) return false;
    a_length = (size_t)(a_end - left->decimal); b_length = (size_t)(b_end - right->decimal);
    if (!onesay_authority_revision_valid(left->decimal, a_length) || !onesay_authority_revision_valid(right->decimal, b_length)) return false;
    compared = a_length == b_length ? memcmp(left->decimal, right->decimal, a_length) : (a_length < b_length ? -1 : 1);
    *order = compared < 0 ? -1 : compared > 0 ? 1 : 0;
    return true;
}
#endif
