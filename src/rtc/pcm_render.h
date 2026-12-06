#ifndef ONESAY_RTC_PCM_RENDER_H
#define ONESAY_RTC_PCM_RENDER_H
#include "onesay_esp32_rtc.h"
#include "audio_render.h"
#include "av_render.h"
typedef struct onesay_rtc_pcm_render onesay_rtc_pcm_render_t;
/* LiveKit's example values (client-sdk-esp32 examples/minimal/main/media.c:66-80, at the pinned version): the decoder's and the
 * renderer's FIFOs, and the fixed output format. */
#define ONESAY_RTC_RENDER_RAW_FIFO_BYTES (8U * 4096U)
#define ONESAY_RTC_RENDER_FIFO_BYTES (100U * 1024U)
#define ONESAY_RTC_RENDER_FIXED_RATE 16000U
#define ONESAY_RTC_RENDER_FIXED_CHANNELS 2U
/* Close is externally serialized, only after official Room destruction/join
 * prevents new callback entries. av_render's own render task can still be inside
 * a write: close then answers ONESAY_ERR_INVALID_ARG and keeps the owner for a
 * retry. The busy check is not a concurrent destruction lock. No render event
 * is a hearing acknowledgment; source and speech epochs remain upstream-owned. */
onesay_err_t onesay_rtc_pcm_render_create(const onesay_rtc_render_callbacks_t *, onesay_rtc_pcm_render_t **);
av_render_handle_t onesay_rtc_pcm_render_handle(onesay_rtc_pcm_render_t *);
/* The first firmware open failure, unchanged (for example ONESAY_ERR_RESOURCE_BUSY);
 * ONESAY_OK when none was observed. Safe from any thread before close. */
onesay_err_t onesay_rtc_pcm_render_firmware_error(onesay_rtc_pcm_render_t *);
void onesay_rtc_pcm_render_cancel(onesay_rtc_pcm_render_t *);
onesay_err_t onesay_rtc_pcm_render_close(onesay_rtc_pcm_render_t **);
#endif
