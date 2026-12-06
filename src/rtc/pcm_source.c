#include "pcm_source.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

struct onesay_rtc_pcm_source {
    esp_capture_audio_src_if_t source;
    esp_capture_handle_t capture;
    onesay_rtc_capture_callbacks_t callbacks;
    atomic_bool cancelled;
    atomic_bool busy;
    atomic_int firmware_error; /* First firmware start failure, unchanged; never retried. */
    bool opened;
    bool started;
};

static esp_capture_audio_info_t pcm_info(void) {
    return (esp_capture_audio_info_t){.format_id = ESP_CAPTURE_FMT_ID_PCM,
        .sample_rate = 16000U, .channel = 1U, .bits_per_sample = 16U};
}
static bool enter(onesay_rtc_pcm_source_t *s) {
    if (atomic_exchange(&s->busy, true)) return false;
    if (atomic_load(&s->cancelled)) { atomic_store(&s->busy, false); return false; }
    return true;
}
static esp_capture_err_t src_open(esp_capture_audio_src_if_t *v) {
    onesay_rtc_pcm_source_t *s = (void *)v;
    if (!enter(s)) return ESP_CAPTURE_ERR_INVALID_STATE;
    s->opened = true;
    atomic_store(&s->busy, false);
    return ESP_CAPTURE_ERR_OK;
}
static esp_capture_err_t src_codecs(esp_capture_audio_src_if_t *v,
    const esp_capture_format_id_t **codecs, uint8_t *count) {
    static const esp_capture_format_id_t codec = ESP_CAPTURE_FMT_ID_PCM;
    if (!v || !codecs || !count) return ESP_CAPTURE_ERR_INVALID_ARG;
    *codecs = &codec; *count = 1U; return ESP_CAPTURE_ERR_OK;
}
static esp_capture_err_t src_fixed(esp_capture_audio_src_if_t *v, const esp_capture_audio_info_t *i) {
    /* Official configuration phase is serialized before its capture task starts. */
    onesay_rtc_pcm_source_t *s = (void *)v;
    if (!s || !i) return ESP_CAPTURE_ERR_INVALID_ARG;
    if (s->started || atomic_load(&s->cancelled)) return ESP_CAPTURE_ERR_INVALID_STATE;
    return i->format_id == ESP_CAPTURE_FMT_ID_PCM && i->sample_rate == 16000U &&
        i->channel == 1U && i->bits_per_sample == 16U ? ESP_CAPTURE_ERR_OK : ESP_CAPTURE_ERR_NOT_SUPPORTED;
}
static esp_capture_err_t src_negotiate(esp_capture_audio_src_if_t *v,
    esp_capture_audio_info_t *in, esp_capture_audio_info_t *out) {
    if (!v || !in || !out) return ESP_CAPTURE_ERR_INVALID_ARG;
    if (in->format_id != ESP_CAPTURE_FMT_ID_PCM) return ESP_CAPTURE_ERR_NOT_SUPPORTED;
    /* The official capture path owns any negotiated conversion to encoder caps. */
    *out = pcm_info(); return ESP_CAPTURE_ERR_OK;
}
static esp_capture_err_t src_start(esp_capture_audio_src_if_t *v) {
    onesay_rtc_pcm_source_t *s = (void *)v;
    if (!enter(s)) return ESP_CAPTURE_ERR_INVALID_STATE;
    onesay_err_t r = ONESAY_ERR_INVALID_ARG;
    if (s->opened && !s->started) {
        r = s->callbacks.start(s->callbacks.context);
        s->started = r == ONESAY_OK;
        int expected = ONESAY_OK;
        if (r != ONESAY_OK) (void)atomic_compare_exchange_strong(&s->firmware_error, &expected, (int)r);
    }
    bool cancelled = atomic_load(&s->cancelled);
    atomic_store(&s->busy, false);
    return r == ONESAY_OK && !cancelled ? ESP_CAPTURE_ERR_OK : ESP_CAPTURE_ERR_INVALID_STATE;
}
static esp_capture_err_t src_read(esp_capture_audio_src_if_t *v, esp_capture_stream_frame_t *f) {
    onesay_rtc_pcm_source_t *s = (void *)v;
    if (!f || !f->data || f->size <= 0 || (f->size % 2) != 0 ||
        f->size > (int)(ONESAY_MAX_AUDIO_FRAME_SAMPLES * sizeof(int16_t)) ||
        ((uintptr_t)f->data % _Alignof(int16_t)) != 0U) return ESP_CAPTURE_ERR_INVALID_ARG;
    if (!enter(s)) { memset(f->data, 0, (size_t)f->size); return ESP_CAPTURE_ERR_INVALID_STATE; }
    onesay_err_t r = ONESAY_ERR_AUDIO_CAPTURE;
    if (s->started) r = s->callbacks.read(s->callbacks.context, (int16_t *)f->data,
        (uint32_t)f->size / 2U, ONESAY_RTC_PCM_CALLBACK_TIMEOUT_MS);
    bool accepted = r == ONESAY_OK && !atomic_load(&s->cancelled);
    if (!accepted) memset(f->data, 0, (size_t)f->size);
    /* No synthetic timestamps: pinned GMF owns the decoded sample clock. */
    atomic_store(&s->busy, false);
    return accepted ? ESP_CAPTURE_ERR_OK : ESP_CAPTURE_ERR_INTERNAL;
}
static esp_capture_err_t src_stop(esp_capture_audio_src_if_t *v) {
    onesay_rtc_pcm_source_t *s = (void *)v;
    if (atomic_exchange(&s->busy, true)) return ESP_CAPTURE_ERR_INVALID_STATE;
    if (s->started) { s->callbacks.stop(s->callbacks.context); s->started = false; }
    atomic_store(&s->busy, false); return ESP_CAPTURE_ERR_OK;
}
static esp_capture_err_t src_close(esp_capture_audio_src_if_t *v) {
    onesay_rtc_pcm_source_t *s = (void *)v;
    esp_capture_err_t r = src_stop(v);
    if (r == ESP_CAPTURE_ERR_OK) s->opened = false;
    return r;
}
onesay_err_t onesay_rtc_pcm_source_create(const onesay_rtc_capture_callbacks_t *cfg,
    onesay_rtc_pcm_source_t **out) {
    if (!out || *out || !cfg || !cfg->start || !cfg->read || !cfg->cancel || !cfg->stop)
        return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_pcm_source_t *s = calloc(1, sizeof(*s));
    if (!s) return ONESAY_ERR_NO_MEMORY;
    s->callbacks = *cfg;
    atomic_init(&s->cancelled, false); atomic_init(&s->busy, false); atomic_init(&s->firmware_error, ONESAY_OK);
    s->source = (esp_capture_audio_src_if_t){.open = src_open, .get_support_codecs = src_codecs,
        .set_fixed_caps = src_fixed, .negotiate_caps = src_negotiate, .start = src_start,
        .read_frame = src_read, .stop = src_stop, .close = src_close};
    esp_capture_cfg_t native = {.audio_src = &s->source};
    esp_capture_err_t r = esp_capture_open(&native, &s->capture);
    if (r != ESP_CAPTURE_ERR_OK || !s->capture) { free(s); return ONESAY_ERR_AUDIO_CAPTURE; }
    *out = s; return ONESAY_OK;
}
esp_capture_handle_t onesay_rtc_pcm_source_handle(onesay_rtc_pcm_source_t *s) {
    return s && !atomic_load(&s->cancelled) ? s->capture : NULL;
}
onesay_err_t onesay_rtc_pcm_source_firmware_error(onesay_rtc_pcm_source_t *s) {
    return s ? (onesay_err_t)atomic_load(&s->firmware_error) : ONESAY_OK;
}
void onesay_rtc_pcm_source_cancel(onesay_rtc_pcm_source_t *s) {
    if (s && !atomic_exchange(&s->cancelled, true)) s->callbacks.cancel(s->callbacks.context);
}
onesay_err_t onesay_rtc_pcm_source_close(onesay_rtc_pcm_source_t **owner) {
    if (!owner) return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_pcm_source_t *s = *owner;
    if (!s) return ONESAY_OK;
    onesay_rtc_pcm_source_cancel(s);
    if (atomic_load(&s->busy)) return ONESAY_ERR_INVALID_ARG;
    esp_capture_err_t stopped = esp_capture_stop(s->capture);
    /* Pinned esp_capture_stop returns INVALID_STATE for an unstarted/already
     * stopped capture; its close explicitly permits and disposes that state. */
    if ((stopped != ESP_CAPTURE_ERR_OK && stopped != ESP_CAPTURE_ERR_INVALID_STATE) ||
        esp_capture_close(s->capture) != ESP_CAPTURE_ERR_OK) return ONESAY_ERR_AUDIO_CAPTURE;
    memset(s, 0, sizeof(*s)); free(s); *owner = NULL; return ONESAY_OK;
}
