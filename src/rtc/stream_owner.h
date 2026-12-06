#ifndef ONESAY_INTERNAL_RTC_STREAM_OWNER_H
#define ONESAY_INTERNAL_RTC_STREAM_OWNER_H
#include "native.h"
#include "packet.h"
/* Optional stream receive owner: native topic registration before connect and your firmware's local receive configuration after it
 * (no Control policy, peer binding or expiry). */
onesay_err_t onesay_rtc_stream_owner_install(onesay_esp32_rtc_t *);
void onesay_rtc_stream_owner_disable(onesay_esp32_rtc_t *);
void onesay_rtc_stream_owner_destroy(onesay_esp32_rtc_t *);
bool onesay_rtc_stream_owner_busy(const onesay_esp32_rtc_t *);
#endif
