/* OneSay adaptation helpers for the pinned Apache-2.0 networking sources. */
#ifndef ONESAY_NATIVE_SECURITY_H
#define ONESAY_NATIVE_SECURITY_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static inline void onesay_secure_clear(void *value, size_t length)
{
    if (value == NULL) return;
    volatile unsigned char *bytes = value;
    while (length > 0) {
        *bytes++ = 0;
        length--;
    }
}

static inline void onesay_secure_free(void *value, size_t length)
{
    onesay_secure_clear(value, length);
    free(value);
}

static inline void onesay_secure_free_string(char *value)
{
    if (value != NULL) onesay_secure_free(value, strlen(value) + 1);
}

#endif
