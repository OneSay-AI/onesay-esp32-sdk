/* Private OneSay policy for the pinned Apache-2.0 ESP-IDF HTTP client. */
#ifndef ONESAY_NATIVE_HTTP_H
#define ONESAY_NATIVE_HTTP_H

#include <stddef.h>
#include "esp_http_client.h"

/* Before open, configure one synchronous request. Counts cumulative header
 * field/value bytes and decoded body bytes before allocation/delivery. Uses
 * one monotonic deadline across I/O; DNS may block.
 * Redirects are disabled. No automatic retries or authorization are added. */
esp_err_t onesay_native_http_begin(esp_http_client_handle_t client, int timeout_ms,
    size_t header_limit, size_t body_limit);

#endif
