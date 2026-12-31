#ifndef ONESAY_INTERNAL_RTC_RPC_OWNER_H
#define ONESAY_INTERNAL_RTC_RPC_OWNER_H
#include "native.h"
#include "packet.h"

/* Optional RPC callee owner. Native invocations copy no native object beyond
 * their synchronous call; no queue, worker, timer or business I/O runs here.
 * Installation reserves a bounded per-instance trampoline slot that is reused
 * only after successful Room destruction has joined native callbacks. The
 * default mode follows your firmware's local configuration (
 * no Control policy, caller list or expiry; agent_callers_only admits only an Agent). */
onesay_err_t onesay_rtc_rpc_owner_install(onesay_esp32_rtc_t *);
void onesay_rtc_rpc_owner_disable(onesay_esp32_rtc_t *);
void onesay_rtc_rpc_owner_destroy(onesay_esp32_rtc_t *);
bool onesay_rtc_rpc_owner_busy(const onesay_esp32_rtc_t *);
/* LiveKit's participant info, for the Agents now in the Room; and the end of a join, after which nobody is known. */
void onesay_rtc_rpc_owner_agents(onesay_esp32_rtc_t *, const livekit_participant_info_t *);
void onesay_rtc_rpc_owner_agents_forget(onesay_esp32_rtc_t *);
#endif
