#ifndef ONESAY_INTERNAL_RTC_RPC_OWNER_H
#define ONESAY_INTERNAL_RTC_RPC_OWNER_H
#include "native.h"
#include "packet.h"

/* Optional RPC callee owner. Native invocations copy no native object beyond
 * their synchronous call; no queue, worker, timer or business I/O runs here.
 * Installation reserves a bounded per-instance trampoline slot that is reused
 * only after successful Room destruction has joined native callbacks. The
 * default mode follows your firmware's local configuration (
 * no Control policy, caller list or expiry). */
onesay_err_t onesay_rtc_rpc_owner_install(onesay_esp32_rtc_t *);
void onesay_rtc_rpc_owner_disable(onesay_esp32_rtc_t *);
void onesay_rtc_rpc_owner_destroy(onesay_esp32_rtc_t *);
bool onesay_rtc_rpc_owner_busy(const onesay_esp32_rtc_t *);
#endif
