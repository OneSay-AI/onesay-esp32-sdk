#include "pcm_render.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

struct onesay_rtc_pcm_render {
    onesay_rtc_render_callbacks_t callbacks;
    audio_render_handle_t audio;
    av_render_handle_t render;
    av_render_audio_frame_info_t info;
    atomic_bool cancelled;
    atomic_bool busy;
    atomic_int firmware_error; /* First firmware open failure, unchanged; never retried. */
    bool opened;
};
static bool enter(onesay_rtc_pcm_render_t *r) {
    if (atomic_exchange(&r->busy, true)) return false;
    if (atomic_load(&r->cancelled)) { atomic_store(&r->busy, false); return false; }
    return true;
}
static audio_render_handle_t render_init(void *cfg, int size) {
    return size == (int)sizeof(onesay_rtc_pcm_render_t) ? cfg : NULL;
}
static int render_open(audio_render_handle_t handle, av_render_audio_frame_info_t *info) {
    onesay_rtc_pcm_render_t *r = handle;
    if (!r || !info || info->bits_per_sample != 16U ||
        (info->channel != 1U && info->channel != 2U) ||
        (info->sample_rate != 8000U && info->sample_rate != 12000U &&
         info->sample_rate != 16000U && info->sample_rate != 24000U && info->sample_rate != 48000U)) return -1;
    if (!enter(r)) return -1;
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    if (!r->opened) {
        result = r->callbacks.open(r->callbacks.context, info->sample_rate, info->channel);
        if (result == ONESAY_OK) { r->info = *info; r->opened = true; }
        int expected = ONESAY_OK;
        if (result != ONESAY_OK) (void)atomic_compare_exchange_strong(&r->firmware_error, &expected, (int)result);
    }
    bool accepted = result == ONESAY_OK && !atomic_load(&r->cancelled);
    atomic_store(&r->busy, false); return accepted ? 0 : -1;
}
static int render_write(audio_render_handle_t handle, av_render_audio_frame_t *f) {
    onesay_rtc_pcm_render_t *r = handle;
    if (!r || !f || f->size < 0 || !enter(r)) return -1;
    int result = -1;
    if (r->opened && f->size == 0 && f->eos) result = 0;
    else if (r->opened && f->data && f->size > 0 &&
        ((uintptr_t)f->data % _Alignof(int16_t)) == 0U &&
        f->size % (2 * r->info.channel) == 0) {
        uint32_t frames = (uint32_t)f->size / (2U * r->info.channel);
        /* Opus maximum frame duration, checked for the actual decoded rate. */
        if (frames <= ONESAY_RTC_RENDER_MAX_FRAMES && frames <= r->info.sample_rate * 120U / 1000U) {
            result = r->callbacks.write(r->callbacks.context, (const int16_t *)f->data,
                frames, f->pts, ONESAY_RTC_PCM_CALLBACK_TIMEOUT_MS) == ONESAY_OK ? 0 : -1;
        }
    }
    if (atomic_load(&r->cancelled)) result = -1;
    atomic_store(&r->busy, false); return result;
}
static int render_latency(audio_render_handle_t handle, uint32_t *out) {
    onesay_rtc_pcm_render_t *r = handle;
    if (!r || !out || !enter(r)) return -1;
    uint32_t value = 0;
    bool known = r->opened && r->callbacks.latency_ms &&
        r->callbacks.latency_ms(r->callbacks.context, &value) == ONESAY_OK &&
        !atomic_load(&r->cancelled);
    if (known) *out = value;
    atomic_store(&r->busy, false); return known ? 0 : -1;
}
static int render_info(audio_render_handle_t handle, av_render_audio_frame_info_t *out) {
    onesay_rtc_pcm_render_t *r = handle;
    if (!r || !out || !enter(r)) return -1;
    bool opened = r->opened;
    if (opened) *out = r->info;
    atomic_store(&r->busy, false); return opened ? 0 : -1;
}
static int render_speed(audio_render_handle_t handle, float speed) {
    onesay_rtc_pcm_render_t *r = handle;
    return r && !atomic_load(&r->cancelled) && speed == 1.0f ? 0 : -1;
}
static int render_close(audio_render_handle_t handle) {
    onesay_rtc_pcm_render_t *r = handle;
    if (!r || atomic_exchange(&r->busy, true)) return -1;
    if (r->opened) { r->callbacks.close(r->callbacks.context); r->opened = false; }
    atomic_store(&r->busy, false); return 0;
}
static void render_deinit(audio_render_handle_t handle) {
    /* The enclosing owner survives official audio wrapper close/free. */
    (void)render_close(handle);
}
onesay_err_t onesay_rtc_pcm_render_create(const onesay_rtc_render_callbacks_t *cfg,
    onesay_rtc_pcm_render_t **out) {
    if (!out || *out || !cfg || !cfg->open || !cfg->write || !cfg->cancel || !cfg->close)
        return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_pcm_render_t *r = calloc(1, sizeof(*r));
    if (!r) return ONESAY_ERR_NO_MEMORY;
    r->callbacks = *cfg; atomic_init(&r->cancelled, false); atomic_init(&r->busy, false);
    atomic_init(&r->firmware_error, ONESAY_OK);
    audio_render_cfg_t audio = {.ops = {.init = render_init, .open = render_open,
        .write = render_write, .get_latency = render_latency, .get_frame_info = render_info,
        .set_speed = render_speed, .close = render_close, .deinit = render_deinit},
        .cfg = r, .cfg_size = sizeof(*r)};
    r->audio = audio_render_alloc_handle(&audio);
    if (!r->audio) { free(r); return ONESAY_ERR_NO_MEMORY; }
    /* LiveKit's own render path (client-sdk-esp32 examples/minimal/main/media.c:66-80, at the pinned version): av_render decodes on its
     * Adec task and renders on ARender, from FIFOs that media_lib places in PSRAM, so LiveKit's subscriber task only queues
     * packets instead of decoding above the Opus encoder on the same core. No drop policy. */
    av_render_cfg_t native = {.audio_render = r->audio, .sync_mode = AV_RENDER_SYNC_NONE,
        .audio_raw_fifo_size = ONESAY_RTC_RENDER_RAW_FIFO_BYTES, .audio_render_fifo_size = ONESAY_RTC_RENDER_FIFO_BYTES,
        .allow_drop_data = false};
    r->render = av_render_open(&native);
    if (!r->render) { audio_render_free_handle(r->audio); free(r); return ONESAY_ERR_NO_MEMORY; }
    /* The example's fixed output, 16 kHz stereo: av_render resamples on Adec. Its setter stores the format and still answers
     * ESP_MEDIA_ERR_WRONG_STATE (av_render 0.9.1 av_render.c:1363-1373), as the example ignores it. */
    av_render_audio_frame_info_t fixed = {.sample_rate = ONESAY_RTC_RENDER_FIXED_RATE, .channel = ONESAY_RTC_RENDER_FIXED_CHANNELS,
        .bits_per_sample = 16U};
    (void)av_render_set_fixed_frame_info(r->render, &fixed);
    *out = r; return ONESAY_OK;
}
av_render_handle_t onesay_rtc_pcm_render_handle(onesay_rtc_pcm_render_t *r) {
    return r && !atomic_load(&r->cancelled) ? r->render : NULL;
}
onesay_err_t onesay_rtc_pcm_render_firmware_error(onesay_rtc_pcm_render_t *r) {
    return r ? (onesay_err_t)atomic_load(&r->firmware_error) : ONESAY_OK;
}
void onesay_rtc_pcm_render_cancel(onesay_rtc_pcm_render_t *r) {
    if (r && !atomic_exchange(&r->cancelled, true)) r->callbacks.cancel(r->callbacks.context);
}
onesay_err_t onesay_rtc_pcm_render_close(onesay_rtc_pcm_render_t **owner) {
    if (!owner) return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_pcm_render_t *r = *owner;
    if (!r) return ONESAY_OK;
    onesay_rtc_pcm_render_cancel(r);
    if (atomic_load(&r->busy)) return ONESAY_ERR_INVALID_ARG;
    if (av_render_close(r->render) != 0) return ONESAY_ERR_PROTOCOL;
    audio_render_free_handle(r->audio);
    memset(r, 0, sizeof(*r)); free(r); *owner = NULL; return ONESAY_OK;
}
