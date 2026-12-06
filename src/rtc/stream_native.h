#ifndef ONESAY_INTERNAL_RTC_STREAM_NATIVE_H
#define ONESAY_INTERNAL_RTC_STREAM_NATIVE_H
#include "native.h"

/* Install once between successful native Room creation and native connect.
 * The owner freezes at most four unique topics and a stable callback context
 * before starting connection. Registration is not authorization. No active
 * native callback may race this call; no registration/unregistration occurs
 * after connect. On partial failure the Room owns earlier registrations until
 * successful destroy. The caller must retain callback/context storage through
 * that destroy, including failure/retry, and must not roll back by unregister.
 * The official unregister operation neither locks nor joins callbacks. */
onesay_err_t onesay_rtc_native_install_stream_topics(onesay_esp32_rtc_t *,
    const char topics[4][65], size_t count, const livekit_data_stream_handler_t *);
#endif
