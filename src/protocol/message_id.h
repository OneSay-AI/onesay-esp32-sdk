#ifndef ONESAY_INTERNAL_MESSAGE_ID_H
#define ONESAY_INTERNAL_MESSAGE_ID_H

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/* Extracted from the event decoder: one counted wire-ID grammar for input and
 * output. A caller chooses the original key before any confirmation. */
static inline bool onesay_valid_message_id(const char *value, size_t length) {
    size_t index;
    if (value == NULL || length < 5U || length > 128U || memcmp(value, "msg_", 4U) != 0) return false;
    for (index = 4U; index < length; index++) {
        if (!((value[index] >= 'a' && value[index] <= 'z') || (value[index] >= '0' && value[index] <= '9'))) return false;
    }
    return true;
}

#endif
