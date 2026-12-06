#ifndef ONESAY_INTERNAL_RTC_ADMISSION_H
#define ONESAY_INTERNAL_RTC_ADMISSION_H

#include "onesay_esp32_contract.h"
#include "onesay_rtc_connection_contract.h"

/* Private owned bootstrap material, never returned by the public RTC facade.
 * Input, expected IDs and output must have separate storage. Failed decoding
 * clears the complete output; the owner clears successful material on close.
 * This decoder checks wire shape, not signature or server authorization. */
typedef onesay_rtc_connection_admission_resource_t onesay_rtc_admission_t;

/* The SDK sets no local acceptance window on connection material. A Device's join token lives min(6 h, the binding's authority end),
 * as LiveKit's, and the servers judge every material's time; the SDK checks its presence and form (onesay_rtc_expiry_valid). */
onesay_err_t onesay_rtc_decode_admission(const char *message, size_t length,
    const char *expected_room, const char *expected_app_session,
    onesay_rtc_admission_t *output);
void onesay_rtc_clear_admission(onesay_rtc_admission_t *value);

/* Server-emitted UTC RFC3339 subset: uppercase T/Z, 0..9 fractional digits,
 * years 1970..9999, no leap seconds. Unsupported representations fail closed.
 * Millisecond projection rounds down, never extending the material lifetime.
 * The adapter supplies its existing trusted wall clock; this is not authority. */
bool onesay_rtc_expiry_milliseconds(const char *timestamp, uint64_t *output);

/* Compare exact server instants without extending sub-millisecond deadlines. */
bool onesay_rtc_expiry_not_after(const char *a, const char *b);

/* Exact nonnegative interval bounded in seconds; preserves nanosecond edges. */
bool onesay_rtc_expiry_interval_within(const char *start, const char *end, uint32_t maximum_seconds);

/* A material expiry in the contract's form (RFC 3339 UTC). Its time is the server's to judge, as
 * LiveKit's clients send the token unchecked and livekit-server verifies exp with its own clock (livekit/protocol auth/verifier.go). */
bool onesay_rtc_expiry_valid(const char *timestamp);

#endif
