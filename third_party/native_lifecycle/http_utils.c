/*
 * SPDX-FileCopyrightText: 2015-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/* Modified by OneSay for the connection lifetime of its TLS, HTTP and WebSocket connectivity; not the upstream file. Upstream: espressif/esp-idf at 7101770dc6db2667b3c477cc31365dd1acd6db4e, components/esp_http_client/lib/http_utils.c. */

#include <string.h>
#include "onesay_native_security.h"
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

#include "esp_log.h"
#include "esp_check.h"
#include "http_utils.h"

#ifndef mem_check
#define mem_check(x) assert(x)
#endif

static const char *TAG = "http_utils";

char *http_utils_join_string(const char *first_str, size_t len_first, const char *second_str, size_t len_second)
{
    size_t first_str_len = len_first > 0 ? len_first : strlen(first_str);
    size_t second_str_len = len_second > 0 ? len_second : strlen(second_str);
    char *ret = NULL;
    if (first_str_len + second_str_len > 0) {
        ret = calloc(1, first_str_len + second_str_len + 1);
        ESP_RETURN_ON_FALSE(ret, NULL, TAG, "Memory exhausted");
        memcpy(ret, first_str, first_str_len);
        memcpy(ret + first_str_len, second_str, second_str_len);
    }
    return ret;
}

char *http_utils_assign_string(char **str, const char *new_str, int len)
{
    if (str == NULL || new_str == NULL) return NULL;
    const size_t length = len < 0 ? strlen(new_str) : (size_t)len;
    char *replacement = calloc(1, length + 1);
    if (replacement == NULL) return NULL;
    /* Allocate before erasing: new_str may alias the current string. */
    memcpy(replacement, new_str, length);
    onesay_secure_free_string(*str);
    *str = replacement;
    return replacement;
}

char *http_utils_append_string(char **str, const char *new_str, int len)
{
    if (str == NULL) return NULL;
    if (new_str == NULL) return *str;
    const size_t length = len < 0 ? strlen(new_str) : (size_t)len;
    const size_t old_length = *str == NULL ? 0 : strlen(*str);
    if (length > (size_t)-1 - old_length - 1) return NULL;
    char *replacement = calloc(1, old_length + length + 1);
    if (replacement == NULL) return NULL;
    if (old_length != 0) memcpy(replacement, *str, old_length);
    memcpy(replacement + old_length, new_str, length);
    onesay_secure_free_string(*str);
    *str = replacement;
    return replacement;
}

void http_utils_trim_whitespace(char **str)
{
    if (str == NULL || *str == NULL) return;
    const size_t original_length = strlen(*str);
    size_t start = 0, end = original_length;
    while (start < end && isspace((unsigned char)(*str)[start])) start++;
    while (end > start && isspace((unsigned char)(*str)[end - 1])) end--;
    memmove(*str, *str + start, end - start);
    /* Erase the old suffix too; strlen after trimming cannot find it. */
    onesay_secure_clear(*str + end - start, original_length - (end - start) + 1);
}

esp_err_t http_utils_get_string_between(const char *str, const char *begin, const char *end, char **out)
{
    *out = NULL;
    char *found = strcasestr(str, begin);
    if (found) {
        found += strlen(begin);
        char *found_end = strcasestr(found, end);
        if (found_end) {
            *out = calloc(1, found_end - found + 1);
            ESP_RETURN_ON_FALSE(*out, ESP_ERR_NO_MEM, TAG, "Memory exhausted");
            memcpy(*out, found, found_end - found);
        }
    }
    return ESP_OK;
}

esp_err_t http_utils_get_string_after(const char *str, const char *begin, char **out)
{
    *out = NULL;
    char *found = strcasestr(str, begin);
    if (found) {
        found += strlen(begin);
        char *found_end = (char *)str + strlen(str);
        if (found_end) {
            *out = calloc(1, found_end - found + 1);
            ESP_RETURN_ON_FALSE(*out, ESP_ERR_NO_MEM, TAG, "Memory exhausted");
            memcpy(*out, found, found_end - found);
        }
    }
    return ESP_OK;
}

int http_utils_str_starts_with(const char *str, const char *start)
{
    int i;
    int match_str_len = strlen(str);
    int start_len = strlen(start);

    if (start_len > match_str_len) {
        return -1;
    }
    for (i = 0; i < start_len; i++) {
        if (tolower(str[i]) != tolower(start[i])) {
            return 1;
        }
    }
    return 0;
}
