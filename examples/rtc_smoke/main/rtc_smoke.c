#include "rtc_smoke.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* 2026-01-01T00:00:00Z. An earlier clock cannot be your firmware's trusted UTC. */
#define ONESAY_RTC_SMOKE_MIN_UNIX_MS 1767225600000ULL
#define ONESAY_RTC_SMOKE_FRAME_US \
    ((uint64_t)ONESAY_MAX_AUDIO_FRAME_SAMPLES * 1000000U / ONESAY_RTC_SMOKE_SAMPLE_RATE_HZ)
#define ONESAY_RTC_SMOKE_PACING_SLICE_MS 5U

static const char *const step_names[ONESAY_RTC_SMOKE_STEP_COUNT] = {
    "configure", "clock", "task_init", "task_connect", "task_stream", "task_terminal", "task_release",
    "rtc_bearer", "rtc_prepare", "rtc_connect_audio", "rtc_connected", "rtc_capture", "rtc_render",
    "rtc_packet_policy", "rtc_packet_send", "rtc_release",
};
static const char *const heap_names[ONESAY_RTC_SMOKE_HEAP_POINTS] = {"start", "after_task", "rtc_active", "end"};
/* Fixed content-free payload: one bounded handoff, never user data. */
static const uint8_t packet_payload[] = {'o', 'n', 'e', 's', 'a', 'y', '.', 'r', 't', 'c', '_',
    's', 'm', 'o', 'k', 'e', '.', 'v', '1'};

static void erase(void *value, size_t length) {
    volatile unsigned char *bytes = value;
    while (length-- > 0U) *bytes++ = 0U;
}

static void record(onesay_rtc_smoke_t *smoke, onesay_rtc_smoke_step_t step, onesay_err_t error) {
    smoke->summary.state[step] = error == ONESAY_OK ? ONESAY_RTC_SMOKE_PASS : ONESAY_RTC_SMOKE_FAIL;
    smoke->summary.error[step] = error;
}

static void measure_heap(onesay_rtc_smoke_t *smoke, onesay_rtc_smoke_heap_point_t point) {
    smoke->port.heap(smoke->port.context, &smoke->summary.heap[point]);
    smoke->summary.heap_measured[point] = true;
}

static uint64_t monotonic_us(const onesay_rtc_smoke_port_t *port) {
    return port->monotonic_us(port->context);
}

static onesay_err_t smoke_wait(onesay_rtc_smoke_t *smoke, uint32_t delay_ms) {
    return smoke->port.wait(smoke->port.context, delay_ms);
}

int16_t onesay_rtc_smoke_sample(uint64_t index) {
    return (int16_t)((int32_t)(index % 256U) * 256 - 32768);
}

/* voice_button passes its board_context to both read_audio and wait. */
static onesay_err_t task_wait(void *context, uint32_t delay_ms) {
    return smoke_wait(context, delay_ms);
}

static uint64_t smoke_now_unix_ms(void *context) {
    const onesay_rtc_smoke_t *smoke = context;
    return smoke->port.now_unix_ms(smoke->port.context);
}

/* Deterministic, finite and paced to real time. Zero samples with
 * finished=false means "not yet due", the existing producer contract. */
static onesay_err_t task_audio(void *context, int16_t *pcm, uint32_t capacity, uint32_t *samples, bool *finished) {
    onesay_rtc_smoke_t *smoke = context;
    *samples = 0U;
    *finished = false;
    const onesay_rtc_smoke_config_t *config = smoke->config;
    if (config->task_audio != NULL) {
        /* Your firmware source supplies (and paces) the Task's audio; the smoke only counts its frames. */
        const onesay_err_t result = config->task_audio(config->task_audio_context, pcm, capacity, samples, finished);
        if (result != ONESAY_OK) return result;
        if (*samples > 0U) smoke->summary.task_frames++;
        if (*finished) smoke->task_audio_finished = true;
        return ONESAY_OK;
    }
    if (capacity < ONESAY_MAX_AUDIO_FRAME_SAMPLES) return ONESAY_ERR_AUDIO_FORMAT;
    const uint32_t frame = smoke->summary.task_frames;
    if (frame >= ONESAY_RTC_SMOKE_TASK_FRAMES) {
        *finished = true;
        return ONESAY_OK;
    }
    const uint64_t now = monotonic_us(&smoke->port);
    if (frame == 0U) smoke->task_anchor_us = now;
    else if (now < smoke->task_anchor_us + (uint64_t)frame * ONESAY_RTC_SMOKE_FRAME_US) return ONESAY_OK;
    const uint64_t first = (uint64_t)frame * ONESAY_MAX_AUDIO_FRAME_SAMPLES;
    for (uint32_t i = 0U; i < ONESAY_MAX_AUDIO_FRAME_SAMPLES; i++) pcm[i] = onesay_rtc_smoke_sample(first + i);
    *samples = ONESAY_MAX_AUDIO_FRAME_SAMPLES;
    smoke->summary.task_frames = frame + 1U;
    *finished = smoke->summary.task_frames == ONESAY_RTC_SMOKE_TASK_FRAMES;
    return ONESAY_OK;
}

/* Synthetic capture: exactly the requested samples, real-time paced within
 * the 40 ms callback budget so the official pipeline never runs ahead of the
 * declared 16 kHz clock. cancel wakes pacing within one short slice. */
static onesay_err_t capture_start(void *context) {
    onesay_rtc_smoke_capture_t *capture = context;
    if (atomic_load(&capture->cancelled)) return ONESAY_ERR_AUDIO_CAPTURE;
    atomic_store(&capture->restart, true);
    return ONESAY_OK;
}

static onesay_err_t capture_read(void *context, int16_t *samples, uint32_t sample_count, uint32_t timeout_ms) {
    onesay_rtc_smoke_capture_t *capture = context;
    if (samples == NULL || sample_count == 0U || sample_count > ONESAY_MAX_AUDIO_FRAME_SAMPLES) {
        atomic_fetch_add(&capture->rejected, 1U);
        return ONESAY_ERR_AUDIO_FORMAT;
    }
    const onesay_rtc_smoke_port_t *port = capture->port;
    uint64_t now = monotonic_us(port);
    if (atomic_exchange(&capture->restart, false)) {
        capture->anchor_us = now;
        capture->paced = 0U;
    }
    const uint64_t due = capture->anchor_us +
        (capture->paced + sample_count) * 1000000U / ONESAY_RTC_SMOKE_SAMPLE_RATE_HZ;
    const uint64_t deadline = now + (uint64_t)timeout_ms * 1000U;
    const uint64_t until = due < deadline ? due : deadline;
    while (now < until) {
        if (atomic_load(&capture->cancelled)) return ONESAY_ERR_AUDIO_CAPTURE;
        const uint64_t remaining_ms = (until - now + 999U) / 1000U;
        const uint32_t slice = remaining_ms < ONESAY_RTC_SMOKE_PACING_SLICE_MS ?
            (uint32_t)remaining_ms : ONESAY_RTC_SMOKE_PACING_SLICE_MS;
        if (port->wait(port->context, slice) != ONESAY_OK) return ONESAY_ERR_AUDIO_CAPTURE;
        now = monotonic_us(port);
    }
    if (atomic_load(&capture->cancelled)) return ONESAY_ERR_AUDIO_CAPTURE;
    for (uint32_t i = 0U; i < sample_count; i++) samples[i] = onesay_rtc_smoke_sample(capture->cursor + i);
    capture->cursor += sample_count;
    capture->paced += sample_count;
    atomic_fetch_add(&capture->reads, 1U);
    atomic_fetch_add(&capture->samples, sample_count);
    return ONESAY_OK;
}

static void capture_cancel(void *context) {
    onesay_rtc_smoke_capture_t *capture = context;
    atomic_store(&capture->cancelled, true);
}

static void capture_stop(void *context) {
    (void)context; /* Nothing to release: the next start re-anchors pacing. */
}

/* Counting sink: accepts the decoded formats the bridge may deliver and
 * counts frames. Success means accepted by this sink, never heard. */
static onesay_err_t render_open(void *context, uint32_t sample_rate, uint8_t channels) {
    onesay_rtc_smoke_render_t *render = context;
    const bool rate = sample_rate == 8000U || sample_rate == 12000U || sample_rate == 16000U ||
        sample_rate == 24000U || sample_rate == 48000U;
    if (atomic_load(&render->cancelled) || !rate || channels < 1U || channels > 2U) {
        atomic_fetch_add(&render->rejected, 1U);
        return ONESAY_ERR_AUDIO_FORMAT;
    }
    atomic_fetch_add(&render->opens, 1U);
    return ONESAY_OK;
}

static onesay_err_t render_write(void *context, const int16_t *samples, uint32_t frame_count,
    uint32_t pts_ms, uint32_t timeout_ms) {
    onesay_rtc_smoke_render_t *render = context;
    (void)pts_ms;
    (void)timeout_ms;
    if (atomic_load(&render->cancelled) || samples == NULL || frame_count == 0U ||
        frame_count > ONESAY_RTC_RENDER_MAX_FRAMES) {
        atomic_fetch_add(&render->rejected, 1U);
        return ONESAY_ERR_AUDIO_FORMAT;
    }
    atomic_fetch_add(&render->frames, frame_count);
    return ONESAY_OK;
}

static void render_cancel(void *context) {
    onesay_rtc_smoke_render_t *render = context;
    atomic_store(&render->cancelled, true);
}

static void render_close(void *context) {
    (void)context;
}

static onesay_err_t release_task(onesay_rtc_smoke_t *smoke) {
    onesay_voice_button_t *task = &smoke->phase.task;
    onesay_err_t result = ONESAY_OK;
    for (uint32_t attempt = 0U; task->active && attempt < ONESAY_RTC_SMOKE_CLOSE_ATTEMPTS; attempt++) {
        if (attempt > 0U && smoke_wait(smoke, ONESAY_RTC_SMOKE_CLOSE_RETRY_MS) != ONESAY_OK) break;
        result = onesay_voice_button_close(task);
    }
    if (task->active) return result != ONESAY_OK ? result : ONESAY_ERR_PROTOCOL;
    smoke->phase_owner = ONESAY_RTC_SMOKE_PHASE_NONE;
    erase(smoke->task_delegation_id, sizeof(smoke->task_delegation_id));
    return ONESAY_OK;
}

static uint32_t authorization_wait_ms(const onesay_rtc_smoke_config_t *config) {
    return config->authorization_wait_ms == 0U ? ONESAY_RTC_SMOKE_AUTHORIZATION_WAIT_DEFAULT_MS : config->authorization_wait_ms;
}

/* Once, after room.joined and before signal.open: your firmware selects the delegation
 * for the real participant; the SDK still validates it at signal.open. */
static onesay_err_t select_task_delegation(onesay_rtc_smoke_t *smoke, onesay_voice_button_t *task) {
    const onesay_rtc_smoke_config_t *config = smoke->config;
    const char *participant = task->client.binding.participant_id;
    size_t length = 0U;
    smoke->task_delegation_selected = true;
    erase(smoke->task_delegation_id, sizeof(smoke->task_delegation_id));
    onesay_err_t result = config->select_task_delegation(config->select_task_delegation_context, participant,
        strlen(participant), authorization_wait_ms(config), smoke->task_delegation_id, sizeof(smoke->task_delegation_id),
        &length);
    if (result == ONESAY_OK && (length >= sizeof(smoke->task_delegation_id) ||
        memchr(smoke->task_delegation_id, '\0', length) != NULL)) result = ONESAY_ERR_INVALID_ARG;
    if (result != ONESAY_OK) {
        erase(smoke->task_delegation_id, sizeof(smoke->task_delegation_id));
        return result;
    }
    smoke->task_delegation_id[length] = '\0';
    task->config.delegation_id = length > 0U ? smoke->task_delegation_id : NULL;
    task->config.delegation_id_length = length;
    return ONESAY_OK;
}

static void run_task(onesay_rtc_smoke_t *smoke) {
    onesay_rtc_smoke_config_t *config = smoke->config;
    onesay_voice_button_t *task = &smoke->phase.task;
    onesay_voice_button_config_t task_config = config->task;
    task_config.read_audio = task_audio;
    task_config.board_context = smoke;
    task_config.wait = task_wait;
    task_config.consume_result = NULL;
    if (task_config.websocket.now == NULL) {
        task_config.websocket.now = smoke->port.websocket_now;
        task_config.websocket.now_context = smoke->port.context;
    }
    const bool cancel_mode = config->task_cancel_message_id != NULL;
    smoke->summary.task_cancel_mode = cancel_mode;
    smoke->phase_owner = ONESAY_RTC_SMOKE_PHASE_TASK;
    onesay_err_t result = onesay_voice_button_init(task, &task_config);
    record(smoke, ONESAY_RTC_SMOKE_STEP_TASK_INIT, result);
    if (result == ONESAY_OK) {
        /* Capability report, Device credential load/exchange, ticket and WSS all happen here. */
        smoke->report_published_us = monotonic_us(&smoke->port);
        result = onesay_voice_button_connect(task);
        record(smoke, ONESAY_RTC_SMOKE_STEP_TASK_CONNECT, result);
        if (smoke->port.stack_high_water_bytes != NULL)
            smoke->stack_after_task_connect_bytes = smoke->port.stack_high_water_bytes(smoke->port.context);
    }
    if (result == ONESAY_OK) {
        bool cancel_sent = false;
        for (uint32_t tick = 0U; result == ONESAY_OK && tick < ONESAY_RTC_SMOKE_TASK_TICKS &&
            !task->completed && !task->cancelled; tick++) {
            result = onesay_voice_button_step(task);
            if (result == ONESAY_OK && config->select_task_delegation != NULL && !smoke->task_delegation_selected &&
                task->client.room_joined && task->client.binding.participant_id[0] != '\0')
                result = select_task_delegation(smoke, task);
            if (result == ONESAY_OK && cancel_mode && !cancel_sent && task->client.task_created &&
                smoke->summary.task_frames > 0U && !task->completed && !task->cancelled) {
                result = onesay_voice_button_cancel(task, config->task_cancel_message_id,
                    config->task_cancel_message_id_length, config->task_cancel_delegation_id,
                    config->task_cancel_delegation_id_length);
                cancel_sent = true;
            }
            if (result == ONESAY_OK && !task->completed && !task->cancelled)
                result = smoke_wait(smoke, ONESAY_RTC_SMOKE_TICK_MS);
        }
        /* A finished bounded loop without terminal follows voice_button. */
        const onesay_err_t incomplete = result != ONESAY_OK ? result : ONESAY_ERR_WIFI_UNAVAILABLE;
        const uint32_t frames = smoke->summary.task_frames;
        record(smoke, ONESAY_RTC_SMOKE_STEP_TASK_STREAM,
            frames > 0U && (cancel_mode ||
                (smoke->config->task_audio != NULL ? smoke->task_audio_finished : frames == ONESAY_RTC_SMOKE_TASK_FRAMES)) ?
                ONESAY_OK : incomplete);
        smoke->summary.task_completed = task->completed;
        smoke->summary.task_cancelled = task->cancelled;
        smoke->summary.task_final_available = task->final.available;
        record(smoke, ONESAY_RTC_SMOKE_STEP_TASK_TERMINAL,
            (cancel_mode ? task->cancelled : task->completed) ? ONESAY_OK :
            task->completed || task->cancelled ? ONESAY_ERR_PROTOCOL : incomplete);
    }
    /* Results stay content: erase both copies before release, never print. */
    if (task->active) onesay_voice_button_clear_results(task);
    record(smoke, ONESAY_RTC_SMOKE_STEP_TASK_RELEASE, release_task(smoke));
}

static onesay_err_t observe_state(onesay_rtc_smoke_t *smoke, onesay_rtc_state_t *state) {
    onesay_rtc_binding_t binding = {0};
    const onesay_err_t result = onesay_esp32_rtc_read_binding(smoke->session, &binding);
    if (result == ONESAY_OK) {
        *state = binding.state;
        smoke->summary.rtc_state = binding.state;
        smoke->summary.rtc_state_observed = true;
    }
    erase(&binding, sizeof(binding));
    return result;
}

/* A native observation, not server authority or proof of remote playback. */
static onesay_err_t wait_connected(onesay_rtc_smoke_t *smoke, uint64_t started_us) {
    for (;;) {
        onesay_rtc_state_t state = ONESAY_RTC_PREPARED;
        onesay_err_t result = observe_state(smoke, &state);
        if (result != ONESAY_OK) return result;
        const uint64_t elapsed_us = monotonic_us(&smoke->port) - started_us;
        if (state == ONESAY_RTC_CONNECTED) {
            smoke->summary.rtc_connect_ms = (uint32_t)(elapsed_us / 1000U);
            return ONESAY_OK;
        }
        if (state == ONESAY_RTC_FAILED || state == ONESAY_RTC_CLOSED) return ONESAY_ERR_PROTOCOL;
        if (elapsed_us >= (uint64_t)ONESAY_RTC_SMOKE_CONNECT_WAIT_MS * 1000U) return ONESAY_ERR_WIFI_UNAVAILABLE;
        result = smoke_wait(smoke, ONESAY_RTC_SMOKE_POLL_MS);
        if (result != ONESAY_OK) return result;
    }
}

/* Bounded window in which the official pipeline must pull synthetic PCM while
 * the session stays connected. Remote render is required only when declared.
 * Media starts later on the official threads, so the first capture start and
 * render open failure (for example resource_busy) is read back unchanged and
 * recorded; an observed render failure is never hidden as SKIPPED. */
static void observe_media(onesay_rtc_smoke_t *smoke) {
    const uint64_t started_us = monotonic_us(&smoke->port);
    const bool require_render = smoke->config->rtc_require_render;
    onesay_err_t result = ONESAY_OK;
    onesay_rtc_media_status_t media = {.capture = ONESAY_OK, .render = ONESAY_OK};
    bool captured = false, rendered = false;
    for (;;) {
        onesay_rtc_state_t state = ONESAY_RTC_PREPARED;
        result = observe_state(smoke, &state);
        if (result == ONESAY_OK && state != ONESAY_RTC_CONNECTED) result = ONESAY_ERR_PROTOCOL;
        if (result == ONESAY_OK) result = onesay_esp32_rtc_read_media_status(smoke->session, &media);
        captured = atomic_load(&smoke->capture.samples) >= ONESAY_RTC_SMOKE_MIN_CAPTURE_SAMPLES;
        rendered = atomic_load(&smoke->render.frames) > 0U;
        if (result != ONESAY_OK || media.capture != ONESAY_OK || (require_render && media.render != ONESAY_OK) ||
            (captured && (rendered || !require_render))) break;
        if (monotonic_us(&smoke->port) - started_us >= (uint64_t)ONESAY_RTC_SMOKE_MEDIA_WAIT_MS * 1000U) break;
        result = smoke_wait(smoke, ONESAY_RTC_SMOKE_POLL_MS);
        if (result != ONESAY_OK) break;
    }
    const bool rejected = atomic_load(&smoke->capture.rejected) > 0U;
    record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_CAPTURE, result != ONESAY_OK ? result :
        media.capture != ONESAY_OK ? media.capture : captured && !rejected ? ONESAY_OK : ONESAY_ERR_AUDIO_CAPTURE);
    if (!require_render && media.render == ONESAY_OK)
        smoke->summary.state[ONESAY_RTC_SMOKE_STEP_RTC_RENDER] = ONESAY_RTC_SMOKE_SKIPPED;
    else record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_RENDER, result != ONESAY_OK ? result :
        media.render != ONESAY_OK ? media.render : rendered ? ONESAY_OK : ONESAY_ERR_WIFI_UNAVAILABLE);
}

static onesay_err_t release_rtc(onesay_rtc_smoke_t *smoke) {
    onesay_err_t result = ONESAY_OK;
    for (uint32_t attempt = 0U; smoke->session != NULL && attempt < ONESAY_RTC_SMOKE_CLOSE_ATTEMPTS; attempt++) {
        if (attempt > 0U && smoke_wait(smoke, ONESAY_RTC_SMOKE_CLOSE_RETRY_MS) != ONESAY_OK) break;
        result = onesay_esp32_rtc_close(&smoke->session);
    }
    if (smoke->session != NULL) return result != ONESAY_OK ? result : ONESAY_ERR_PROTOCOL;
    if (smoke->phase.rtc.control.initialized) {
        result = onesay_esp32_control_deinit(&smoke->phase.rtc.control);
        if (result != ONESAY_OK) return result;
    }
    erase(&smoke->phase, sizeof(smoke->phase));
    smoke->phase_owner = ONESAY_RTC_SMOKE_PHASE_NONE;
    return ONESAY_OK;
}

static void copy_counters(onesay_rtc_smoke_t *smoke) {
    smoke->summary.capture_reads = (uint32_t)atomic_load(&smoke->capture.reads);
    smoke->summary.capture_samples = (uint32_t)atomic_load(&smoke->capture.samples);
    smoke->summary.capture_rejected = (uint32_t)atomic_load(&smoke->capture.rejected);
    smoke->summary.render_opens = (uint32_t)atomic_load(&smoke->render.opens);
    smoke->summary.render_frames = (uint32_t)atomic_load(&smoke->render.frames);
    smoke->summary.render_rejected = (uint32_t)atomic_load(&smoke->render.rejected);
}

/* Strict reader for the canonical DeviceAccessTokenEnvelope, application code
 * over the borrowed public response: {"data":{...}} holding exactly
 * access_token (compact signed token), token_type "Bearer" and expires_at,
 * each once, in any order, with JSON whitespace. Any other shape, escape or
 * trailing byte fails closed; only the token is copied out. */
typedef struct {
    const char *at;
    const char *end;
} token_reader_t;

typedef struct {
    uint8_t *output;
    size_t capacity;
    size_t length;
} device_token_t;

static void skip_space(token_reader_t *reader) {
    while (reader->at < reader->end &&
        (*reader->at == ' ' || *reader->at == '\t' || *reader->at == '\n' || *reader->at == '\r')) reader->at++;
}

static bool consume(token_reader_t *reader, char expected) {
    skip_space(reader);
    if (reader->at >= reader->end || *reader->at != expected) return false;
    reader->at++;
    return true;
}

/* No accepted key or value needs an escape or a non-ASCII byte. */
static bool read_string(token_reader_t *reader, const char **value, size_t *length) {
    if (!consume(reader, '"')) return false;
    const char *const start = reader->at;
    while (reader->at < reader->end && *reader->at != '"') {
        const unsigned char c = (unsigned char)*reader->at;
        if (c < 0x20U || c == '\\' || c >= 0x80U) return false;
        reader->at++;
    }
    if (reader->at >= reader->end) return false;
    *value = start;
    *length = (size_t)(reader->at - start);
    reader->at++;
    return true;
}

static bool same(const char *value, size_t length, const char *expected) {
    return length == strlen(expected) && memcmp(value, expected, length) == 0;
}

static bool compact_token(const char *value, size_t length) {
    size_t segment = 0U;
    unsigned separators = 0U;
    for (size_t index = 0U; index < length; index++) {
        const char c = value[index];
        if (c == '.') {
            if (segment == 0U || ++separators > 2U) return false;
            segment = 0U;
        } else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_') {
            segment++;
        } else {
            return false;
        }
    }
    return separators == 2U && segment > 0U;
}

/* RFC 3339 shape only; the server's signed expiry stays authoritative. */
static bool timestamp_shape(const char *value, size_t length) {
    if (length < 20U || length > 39U || value[4] != '-' || value[7] != '-' || value[10] != 'T') return false;
    for (size_t index = 0U; index < length; index++) {
        const char c = value[index];
        if (!((c >= '0' && c <= '9') || c == '-' || c == ':' || c == 'T' || c == 'Z' || c == '.' || c == '+')) return false;
    }
    return true;
}

static onesay_err_t receive_device_token(void *context, const char *response, size_t length) {
    device_token_t *const token = context;
    token_reader_t reader = {response, response == NULL ? NULL : response + length};
    const char *key = NULL, *value = NULL, *access = NULL;
    size_t key_length = 0U, value_length = 0U, access_length = 0U;
    unsigned seen = 0U;
    if (response == NULL || !consume(&reader, '{') || !read_string(&reader, &key, &key_length) ||
        !same(key, key_length, "data") || !consume(&reader, ':') || !consume(&reader, '{')) return ONESAY_ERR_INVALID_ARG;
    for (unsigned field = 0U; field < 3U; field++) {
        if ((field > 0U && !consume(&reader, ',')) || !read_string(&reader, &key, &key_length) ||
            !consume(&reader, ':') || !read_string(&reader, &value, &value_length)) return ONESAY_ERR_INVALID_ARG;
        unsigned bit = 0U;
        bool valid = false;
        if (same(key, key_length, "access_token")) {
            bit = 1U; valid = compact_token(value, value_length);
            access = value; access_length = value_length;
        } else if (same(key, key_length, "token_type")) {
            bit = 2U; valid = same(value, value_length, "Bearer");
        } else if (same(key, key_length, "expires_at")) {
            bit = 4U; valid = timestamp_shape(value, value_length);
        }
        if (!valid || (seen & bit) != 0U) return ONESAY_ERR_INVALID_ARG;
        seen |= bit;
    }
    if (!consume(&reader, '}') || !consume(&reader, '}')) return ONESAY_ERR_INVALID_ARG;
    skip_space(&reader);
    if (reader.at != reader.end || seen != 7U || access_length > token->capacity) return ONESAY_ERR_INVALID_ARG;
    memcpy(token->output, access, access_length);
    token->length = access_length;
    return ONESAY_OK;
}

/* The Device credential chain: the existing firmware secure store loads the
 * Device secret into phase storage; it is the Authorization of exactly one
 * exchangeDeviceAccessToken through the public request and is erased
 * whatever happens, before the RTC owner sees any bearer. */
static onesay_err_t exchange_device_bearer(onesay_rtc_smoke_t *smoke, onesay_esp32_control_context_t *control) {
    const onesay_credential_store_t *const store = &smoke->config->task.credentials;
    uint8_t *const secret = smoke->phase.rtc.device_secret;
    const size_t capacity = sizeof(smoke->phase.rtc.device_secret);
    size_t secret_length = 0U;
    device_token_t token = {.output = smoke->phase.rtc.bearer, .capacity = ONESAY_CONTROL_ACCESS_TOKEN_BYTES};
    onesay_err_t result = store->load == NULL ? ONESAY_ERR_AUTH : store->load(store->context, secret, capacity, &secret_length);
    if (result == ONESAY_OK && (secret_length == 0U || secret_length > capacity)) result = ONESAY_ERR_AUTH;
    if (result == ONESAY_OK) {
        const onesay_esp32_control_request_t request = {.operation_id = "exchangeDeviceAccessToken",
            .bearer = secret, .bearer_length = secret_length, .body = "{}", .body_length = 2U};
        result = onesay_esp32_control_request(control, &request, receive_device_token, &token);
    }
    erase(secret, capacity);
    if (result != ONESAY_OK) {
        erase(token.output, token.capacity);
        token.length = 0U;
    }
    smoke->phase.rtc.bearer_length = token.length;
    return result;
}

/* The Device secret belongs to the Task Control scope. It is never sent on a
 * Control owner configured for another environment, Device, Project or
 * Environment: the server would reject it there, but it would be disclosed. */
static bool same_device_scope(const onesay_esp32_control_config_t *task, const onesay_esp32_control_config_t *rtc) {
    return task->environment == rtc->environment &&
        strncmp(task->device_id, rtc->device_id, sizeof(task->device_id)) == 0 &&
        strncmp(task->project_id, rtc->project_id, sizeof(task->project_id)) == 0 &&
        strncmp(task->environment_id, rtc->environment_id, sizeof(task->environment_id)) == 0;
}

static onesay_err_t load_rtc_bearer(onesay_rtc_smoke_t *smoke, onesay_esp32_control_context_t *control) {
    onesay_rtc_smoke_config_t *config = smoke->config;
    if ((config->load_rtc_bearer != NULL) == config->rtc_bearer_from_device_credential) return ONESAY_ERR_AUTH;
    if (config->load_rtc_bearer != NULL) return config->load_rtc_bearer(config->rtc_bearer_context,
        smoke->phase.rtc.bearer, ONESAY_CONTROL_ACCESS_TOKEN_BYTES, &smoke->phase.rtc.bearer_length);
    if (!same_device_scope(&config->task.control, &config->rtc_control)) return ONESAY_ERR_AUTH;
    const onesay_err_t result = onesay_esp32_control_init(control, &config->rtc_control);
    return result == ONESAY_OK ? exchange_device_bearer(smoke, control) : result;
}

static void run_rtc(onesay_rtc_smoke_t *smoke) {
    onesay_rtc_smoke_config_t *config = smoke->config;
    erase(&smoke->phase, sizeof(smoke->phase));
    smoke->phase_owner = ONESAY_RTC_SMOKE_PHASE_RTC;
    uint8_t *const bearer = smoke->phase.rtc.bearer;
    size_t *const bearer_length = &smoke->phase.rtc.bearer_length;
    onesay_esp32_control_context_t *const control = &smoke->phase.rtc.control;
    onesay_err_t result = load_rtc_bearer(smoke, control);
    if (result == ONESAY_OK && (*bearer_length == 0U || *bearer_length > ONESAY_CONTROL_ACCESS_TOKEN_BYTES))
        result = ONESAY_ERR_AUTH;
    if (result == ONESAY_OK && config->rtc_bearer_from_device_credential &&
        monotonic_us(&smoke->port) - smoke->report_published_us > ONESAY_RTC_SMOKE_REPORT_REFRESH_US)
    {
        /* Defensive - the smoke's RTC phase normally starts well within 240 s of the Task
         * connect; if it does not, the RTC Control owner publishes the report again, in Device-credential mode only (the
         * only mode holding the secret), erased as in the exchange. */
        const onesay_credential_store_t *const store = &config->task.credentials;
        uint8_t *const secret = smoke->phase.rtc.device_secret;
        const size_t capacity = sizeof(smoke->phase.rtc.device_secret);
        size_t secret_length = 0U;
        result = store->load == NULL ? ONESAY_ERR_AUTH : store->load(store->context, secret, capacity, &secret_length);
        if (result == ONESAY_OK && (secret_length == 0U || secret_length > capacity)) result = ONESAY_ERR_AUTH;
        if (result == ONESAY_OK) result = onesay_esp32_control_publish_capabilities(control, secret, secret_length, true);
        erase(secret, capacity);
    }
    record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_BEARER, result);
    if (result == ONESAY_OK) {
        /* Device-credential mode already initialized the owner for its exchange. */
        if (!control->initialized) result = onesay_esp32_control_init(control, &config->rtc_control);
        if (result == ONESAY_OK) result = onesay_esp32_rtc_prepare(control, bearer, *bearer_length,
            &config->rtc_connection, config->rtc_connection_delegation_id, &smoke->session);
        onesay_rtc_state_t prepared_state = ONESAY_RTC_PREPARED;
        if (result == ONESAY_OK) result = observe_state(smoke, &prepared_state);
        record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_PREPARE, result);
    }
    if (result == ONESAY_OK) {
        onesay_rtc_audio_config_t audio = {0};
        memcpy(audio.source_id, config->rtc_source_id, sizeof(audio.source_id));
        audio.source_id[sizeof(audio.source_id) - 1U] = '\0';
        atomic_store(&smoke->capture.restart, true);
        audio.capture = (onesay_rtc_capture_callbacks_t){.context = &smoke->capture, .start = capture_start,
            .read = capture_read, .cancel = capture_cancel, .stop = capture_stop};
        audio.render = (onesay_rtc_render_callbacks_t){.context = &smoke->render, .open = render_open,
            .write = render_write, .latency_ms = NULL, .cancel = render_cancel, .close = render_close};
        audio.now_unix_ms = smoke_now_unix_ms;
        audio.clock_context = smoke;
        const uint64_t started_us = monotonic_us(&smoke->port);
        result = onesay_esp32_rtc_connect_audio(smoke->session, control, bearer, *bearer_length, &audio);
        record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_CONNECT_AUDIO, result);
        if (result == ONESAY_OK) {
            result = wait_connected(smoke, started_us);
            record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_CONNECTED, result);
        }
    }
    if (result == ONESAY_OK) {
        observe_media(smoke);
        measure_heap(smoke, ONESAY_RTC_SMOKE_HEAP_RTC_ACTIVE);
        /* Your firmware's local packet configuration, no Control request (LiveKit's grant only). */
        result = onesay_esp32_rtc_configure_packet_policy(smoke->session, &config->rtc_packet_config);
        record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_PACKET_POLICY, result);
    }
    if (result == ONESAY_OK) {
        const char *destinations[1] = {config->rtc_packet_destination};
        const onesay_rtc_send_packet_t packet = {.payload = packet_payload, .payload_length = sizeof(packet_payload),
            .topic = config->rtc_packet_topic, .destination_identities = config->rtc_packet_destination != NULL ? destinations : NULL,
            .destination_count = config->rtc_packet_destination != NULL ? 1U : 0U, .reliable = config->rtc_packet_reliable};
        result = onesay_esp32_rtc_send_packet(smoke->session, &packet);
        record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_PACKET_SEND, result);
        if (result == ONESAY_OK) smoke->summary.packet_bytes = (uint32_t)sizeof(packet_payload);
    }
    /* The SDK borrows the bearer per call; erase this copy whatever happens. */
    erase(bearer, ONESAY_CONTROL_ACCESS_TOKEN_BYTES);
    *bearer_length = 0U;
    record(smoke, ONESAY_RTC_SMOKE_STEP_RTC_RELEASE, release_rtc(smoke));
    copy_counters(smoke);
}

static onesay_err_t finish(onesay_rtc_smoke_t *smoke) {
    measure_heap(smoke, ONESAY_RTC_SMOKE_HEAP_END);
    if (smoke->port.stack_high_water_bytes != NULL)
        smoke->summary.stack_high_water_bytes = smoke->port.stack_high_water_bytes(smoke->port.context);
    smoke->summary.retained = smoke->phase_owner != ONESAY_RTC_SMOKE_PHASE_NONE;
    onesay_err_t first = ONESAY_OK;
    bool pass = !smoke->summary.retained;
    for (size_t step = 0U; step < ONESAY_RTC_SMOKE_STEP_COUNT; step++) {
        const onesay_rtc_smoke_state_t state = smoke->summary.state[step];
        if (state == ONESAY_RTC_SMOKE_PASS ||
            (step == ONESAY_RTC_SMOKE_STEP_RTC_RENDER && state == ONESAY_RTC_SMOKE_SKIPPED)) continue;
        pass = false;
        if (first == ONESAY_OK) first = state == ONESAY_RTC_SMOKE_FAIL ? smoke->summary.error[step] : ONESAY_ERR_PROTOCOL;
    }
    smoke->summary.pass = pass;
    return pass ? ONESAY_OK : first != ONESAY_OK ? first : ONESAY_ERR_PROTOCOL;
}

onesay_err_t onesay_rtc_smoke_run(onesay_rtc_smoke_t *smoke, onesay_rtc_smoke_configure_fn configure,
    onesay_rtc_smoke_config_t *config, const onesay_rtc_smoke_port_t *port) {
    if (smoke == NULL || configure == NULL || config == NULL || port == NULL || port->wait == NULL ||
        port->monotonic_us == NULL || port->now_unix_ms == NULL || port->websocket_now == NULL ||
        port->heap == NULL || smoke->phase_owner != ONESAY_RTC_SMOKE_PHASE_NONE) return ONESAY_ERR_INVALID_ARG;
    erase(smoke, sizeof(*smoke));
    smoke->port = *port;
    smoke->config = config;
    smoke->capture.port = &smoke->port;
    memset(config, 0, sizeof(*config));
    onesay_err_t result = configure(config);
    /* Your firmware's authorization wait stays below the server's 45 s connection timeout. */
    if (result == ONESAY_OK && config->authorization_wait_ms > ONESAY_RTC_SMOKE_AUTHORIZATION_WAIT_MAX_MS)
        result = ONESAY_ERR_INVALID_ARG;
    record(smoke, ONESAY_RTC_SMOKE_STEP_CONFIGURE, result);
    /* After firmware network bring-up and before any SDK allocation. */
    measure_heap(smoke, ONESAY_RTC_SMOKE_HEAP_START);
    if (result == ONESAY_OK) {
        result = smoke->port.now_unix_ms(smoke->port.context) >= ONESAY_RTC_SMOKE_MIN_UNIX_MS ?
            ONESAY_OK : ONESAY_ERR_INVALID_ARG;
        record(smoke, ONESAY_RTC_SMOKE_STEP_CLOCK, result);
    }
    if (result == ONESAY_OK) {
        run_task(smoke);
        measure_heap(smoke, ONESAY_RTC_SMOKE_HEAP_AFTER_TASK);
        /* Never overwrite a retained Task owner with RTC phase storage. */
        if (smoke->phase_owner == ONESAY_RTC_SMOKE_PHASE_NONE) run_rtc(smoke);
    }
    return finish(smoke);
}

onesay_err_t onesay_rtc_smoke_retry_release(onesay_rtc_smoke_t *smoke) {
    if (smoke == NULL) return ONESAY_ERR_INVALID_ARG;
    onesay_err_t result = ONESAY_OK;
    if (smoke->phase_owner == ONESAY_RTC_SMOKE_PHASE_TASK) result = release_task(smoke);
    else if (smoke->phase_owner == ONESAY_RTC_SMOKE_PHASE_RTC) result = release_rtc(smoke);
    smoke->summary.retained = smoke->phase_owner != ONESAY_RTC_SMOKE_PHASE_NONE;
    return result;
}

typedef struct {
    char *output;
    size_t capacity;
    size_t length;
    bool overflow;
} writer_t;

static void put(writer_t *writer, const char *format, ...) {
    if (writer->overflow) return;
    va_list arguments;
    va_start(arguments, format);
    const int written = vsnprintf(writer->output + writer->length, writer->capacity - writer->length, format, arguments);
    va_end(arguments);
    if (written < 0 || (size_t)written >= writer->capacity - writer->length) writer->overflow = true;
    else writer->length += (size_t)written;
}

static const char *state_name(onesay_rtc_smoke_state_t state) {
    switch (state) {
        case ONESAY_RTC_SMOKE_PASS: return "PASS";
        case ONESAY_RTC_SMOKE_FAIL: return "FAIL";
        case ONESAY_RTC_SMOKE_SKIPPED: return "SKIPPED";
        default: return "NOT_RUN";
    }
}

static const char *rtc_state_name(const onesay_rtc_smoke_summary_t *summary) {
    if (!summary->rtc_state_observed) return "UNOBSERVED";
    switch (summary->rtc_state) {
        case ONESAY_RTC_PREPARED: return "PREPARED";
        case ONESAY_RTC_CONNECTING: return "CONNECTING";
        case ONESAY_RTC_CONNECTED: return "CONNECTED";
        case ONESAY_RTC_RECONNECTING: return "RECONNECTING";
        case ONESAY_RTC_FAILED: return "FAILED";
        case ONESAY_RTC_CLOSED: return "CLOSED";
        default: return "UNKNOWN";
    }
}

static const char *boolean(bool value) {
    return value ? "true" : "false";
}

onesay_err_t onesay_rtc_smoke_format_summary(const onesay_rtc_smoke_summary_t *summary,
    char *output, size_t capacity, size_t *length) {
    if (summary == NULL || output == NULL || capacity == 0U || length == NULL) return ONESAY_ERR_INVALID_ARG;
    writer_t writer = {.output = output, .capacity = capacity};
    output[0] = '\0';
    *length = 0U;
    put(&writer, "%s{\"schema_version\":%u,\"result\":\"%s\",\"steps\":[", ONESAY_RTC_SMOKE_SUMMARY_PREFIX,
        ONESAY_RTC_SMOKE_SCHEMA_VERSION, summary->pass ? "PASS" : "FAIL");
    for (size_t step = 0U; step < ONESAY_RTC_SMOKE_STEP_COUNT; step++) {
        put(&writer, "%s{\"id\":\"%s\",\"state\":\"%s\",\"error\":%d}", step == 0U ? "" : ",",
            step_names[step], state_name(summary->state[step]), (int)summary->error[step]);
    }
    put(&writer, "],\"heap\":{");
    for (size_t point = 0U; point < ONESAY_RTC_SMOKE_HEAP_POINTS; point++) {
        const onesay_rtc_smoke_heap_t *heap = &summary->heap[point];
        if (!summary->heap_measured[point]) put(&writer, "%s\"%s\":null", point == 0U ? "" : ",", heap_names[point]);
        else put(&writer, "%s\"%s\":{\"free_internal\":%lu,\"free_spiram\":%lu,\"minimum_free_internal\":%lu,"
            "\"largest_internal_block\":%lu}", point == 0U ? "" : ",", heap_names[point],
            (unsigned long)heap->free_internal, (unsigned long)heap->free_spiram,
            (unsigned long)heap->minimum_free_internal, (unsigned long)heap->largest_internal_block);
    }
    put(&writer, "},\"task\":{\"mode\":\"%s\",\"frames\":%lu,\"completed\":%s,\"cancelled\":%s,\"final_available\":%s},",
        summary->task_cancel_mode ? "cancel" : "final", (unsigned long)summary->task_frames,
        boolean(summary->task_completed), boolean(summary->task_cancelled), boolean(summary->task_final_available));
    put(&writer, "\"rtc\":{\"state\":\"%s\",\"connect_ms\":%lu,\"capture_reads\":%lu,\"capture_samples\":%lu,"
        "\"capture_rejected\":%lu,\"render_opens\":%lu,\"render_frames\":%lu,\"render_rejected\":%lu,\"packet_bytes\":%lu},",
        rtc_state_name(summary), (unsigned long)summary->rtc_connect_ms, (unsigned long)summary->capture_reads,
        (unsigned long)summary->capture_samples, (unsigned long)summary->capture_rejected,
        (unsigned long)summary->render_opens, (unsigned long)summary->render_frames,
        (unsigned long)summary->render_rejected, (unsigned long)summary->packet_bytes);
    put(&writer, "\"stack_high_water_bytes\":%lu,\"retained\":%s}",
        (unsigned long)summary->stack_high_water_bytes, boolean(summary->retained));
    if (writer.overflow) {
        erase(output, capacity);
        return ONESAY_ERR_BUFFER_OVERFLOW;
    }
    *length = writer.length;
    return ONESAY_OK;
}

/* firmware supplies secure storage, bearer source, trust/UTC, connected network and
 * IDs. Control HTTP, Task WSS and RTC always use the real public SDK adapters. */
__attribute__((weak)) onesay_err_t onesay_rtc_smoke_configure(onesay_rtc_smoke_config_t *config) {
    (void)config;
    return ONESAY_ERR_AUTH;
}
