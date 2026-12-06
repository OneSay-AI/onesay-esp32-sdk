/* SPDX-License-Identifier: Apache-2.0 */
#pragma once
#include <stddef.h>
#include "esp_tls.h"

#define ONESAY_NATIVE_DNS_SLOTS 4U
#define ONESAY_NATIVE_DNS_ADDRESS_BYTES 64U

/* Private connectivity bridge. Jobs own only a bounded copy of the hostname;
 * no caller pointer, credential or socket survives a lookup timeout. */
esp_err_t onesay_native_dns_lookup(const char *hostname, size_t length,
    esp_tls_addr_family_t family, int timeout_ms,
    char numeric[ONESAY_NATIVE_DNS_ADDRESS_BYTES]);

/* Reap completed abandoned jobs without waiting; return occupied job count. */
size_t onesay_native_dns_pending(void);
