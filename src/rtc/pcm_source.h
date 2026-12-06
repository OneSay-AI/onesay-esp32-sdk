#ifndef ONESAY_RTC_PCM_SOURCE_H
#define ONESAY_RTC_PCM_SOURCE_H
#include "onesay_esp32_rtc.h"
#include "esp_capture.h"

/* Private ownership. Close is externally serialized and permitted only after
 * official Room destruction/join prevents new callback entries. The busy check
 * is not a concurrent destruction lock. A busy callback retains ownership for
 * explicit cleanup; never free its context. Official configuration/start/stop
 * callbacks follow the capture runtime's serialized lifecycle. */
typedef struct onesay_rtc_pcm_source onesay_rtc_pcm_source_t;
onesay_err_t onesay_rtc_pcm_source_create(const onesay_rtc_capture_callbacks_t *, onesay_rtc_pcm_source_t **);
esp_capture_handle_t onesay_rtc_pcm_source_handle(onesay_rtc_pcm_source_t *);
/* The first firmware start failure, unchanged (for example ONESAY_ERR_RESOURCE_BUSY);
 * ONESAY_OK when none was observed. Safe from any thread before close. */
onesay_err_t onesay_rtc_pcm_source_firmware_error(onesay_rtc_pcm_source_t *);
void onesay_rtc_pcm_source_cancel(onesay_rtc_pcm_source_t *);
onesay_err_t onesay_rtc_pcm_source_close(onesay_rtc_pcm_source_t **);
#endif
