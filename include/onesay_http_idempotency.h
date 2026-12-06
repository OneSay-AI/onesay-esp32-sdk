/* Generated from canonical HTTP specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_HTTP_IDEMPOTENCY_H
#define ONESAY_HTTP_IDEMPOTENCY_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#define ONESAY_HTTP_IDEMPOTENCY_KEY_MIN_BYTES 8U
#define ONESAY_HTTP_IDEMPOTENCY_KEY_MAX_BYTES 255U
static inline bool onesay_http_idempotency_key_valid(const char *value, size_t length) {
 size_t i;
 if (!value || length < ONESAY_HTTP_IDEMPOTENCY_KEY_MIN_BYTES || length > ONESAY_HTTP_IDEMPOTENCY_KEY_MAX_BYTES) return false;
 for(i=0;i<length;i++) if (!value[i] || !strchr("-.0123456789:ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz",(unsigned char)value[i])) return false;
 return true;
}
#endif
