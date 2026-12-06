#ifndef ONESAY_INTERNAL_RTC_PUBLICATION_H
#define ONESAY_INTERNAL_RTC_PUBLICATION_H
#include "admission.h"

/* Scoped audio publication decoder for device-initiated calls and prepared
 * audio publication resources. No native API, permission cache or alternate
 * transport. All inputs and output use independent storage. Output is private
 * owned material; a malformed response clears output. */
typedef onesay_rtc_publication_admission_resource_t onesay_rtc_publication_t;
onesay_err_t onesay_rtc_decode_audio_publication(const char *, size_t,
    const onesay_rtc_admission_t *, const char *source_id, uint64_t now_unix_ms,
    onesay_rtc_publication_t *);
void onesay_rtc_clear_publication(onesay_rtc_publication_t *);
/* StartDeviceAgentCall's 201 {data: {room_id, app_session_id, connection, publication}}. The
 * connection goes through onesay_rtc_decode_admission (expected Room and AppSession = the answer's) and the publication
 * through the scoped publication decoder (that connection, source_id, now). Exact objects only; failure clears both outputs. */
onesay_err_t onesay_rtc_decode_started_call(const char *body, size_t length, const char *source_id, uint64_t now_unix_ms,
    onesay_rtc_admission_t *connection, onesay_rtc_publication_t *publication);
#endif
