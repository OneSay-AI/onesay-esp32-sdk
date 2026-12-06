/* SPDX-License-Identifier: Apache-2.0 */
#pragma once
#include "esp_tls.h"

/* Private bridge between the two pinned adapted dependency translation units.
 * This reports buffered protocol work, not application-readable byte counts. */
int onesay_native_tls_read_pending(esp_tls_t *tls);
