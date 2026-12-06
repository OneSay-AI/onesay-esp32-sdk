#ifndef ONESAY_INTERNAL_RTC_SELECTION_H
#define ONESAY_INTERNAL_RTC_SELECTION_H
#include "../protocol/json.h"
#include <string.h>

/* An untrusted per-operation selector, never inherited from a connection or
 * stored as an authorization decision. Copy before caller callbacks run. */
static inline bool onesay_rtc_copy_delegation(const char *value, char out[31]) {
    memset(out, 0, 31U);
    if (value == NULL) return true;
    size_t length = 0U;
    while (length < 31U && value[length] != '\0') length++;
    if (length != 30U || !onesay_json_valid_resource_id(value, "dlg_")) return false;
    memcpy(out, value, 31U);
    return true;
}
#endif
