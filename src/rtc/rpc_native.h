#ifndef ONESAY_INTERNAL_RTC_RPC_NATIVE_H
#define ONESAY_INTERNAL_RTC_RPC_NATIVE_H
#include "native.h"

/* Install once between successful native Room creation and native connect.
 * The official manager stores each method pointer as its key: method storage
 * must stay unchanged until successful Room destroy. Registration is not
 * authorization. No registration/unregistration occurs after connect; on
 * partial failure the Room owns earlier registrations until destroy. The
 * official unregister operation neither locks nor joins callbacks. */
onesay_err_t onesay_rtc_native_install_rpc_methods(onesay_esp32_rtc_t *,
    const onesay_rtc_rpc_method_t *methods, size_t count, livekit_rpc_handler_t);

/* Exactly one synchronous result for this borrowed invocation, before the
 * native handler returns. NULL payload sends the fixed application error with
 * no message/data. The native manager addresses it to the original
 * caller. A true return is native send acceptance only, never server or peer
 * acceptance; no retry follows either outcome. */
bool onesay_rtc_native_rpc_reply(const livekit_rpc_invocation_t *, const char *payload);
#endif
