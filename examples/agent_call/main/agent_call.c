#include "agent_call.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The sequence composes the public Control and RTC owners only; capture and render stay your firmware's,
 * behind thin counting forwarders. */

static void erase(void *value, size_t length) {
    volatile unsigned char *bytes = value;
    while (length-- > 0U) *bytes++ = 0U;
}

/* Strnlen is POSIX, not C11; the Linux host proof compiles with -std=c11, where glibc does not
 * declare it. A bounded memchr gives the same length (capacity when unterminated). */
static size_t bounded_length(const char *value, size_t capacity) {
    const char *end = memchr(value, '\0', capacity);
    return end != NULL ? (size_t)(end - value) : capacity;
}

static void record(onesay_agent_call_t *call, onesay_agent_call_step_t step, onesay_err_t error) {
    call->summary.state[step] = error == ONESAY_OK ? ONESAY_AGENT_CALL_PASS : ONESAY_AGENT_CALL_FAIL;
    call->summary.error[step] = error;
    /* The first failure keeps the service's public code, read before release closes Control. */
    if (error != ONESAY_OK && call->summary.server_error[0] == '\0' && call->control.initialized) {
        const onesay_esp32_control_error_t last = onesay_esp32_control_last_error(&call->control);
        const size_t length = bounded_length(last.code, sizeof(last.code));
        if (length > 0U && length < sizeof(call->summary.server_error)) {
            memcpy(call->summary.server_error, last.code, length);
            call->summary.server_error[length] = '\0';
        }
    }
}

static void measure_heap(onesay_agent_call_t *call, onesay_agent_call_heap_point_t point) {
    if (call->port.heap == NULL) return;
    call->port.heap(call->port.context, &call->summary.heap[point]);
    call->summary.heap_measured[point] = true;
}

static uint64_t monotonic_us(const onesay_agent_call_port_t *port) {
    return port->monotonic_us(port->context);
}

/* The jitter of one start wait, 0 to ONESAY_AGENT_CALL_START_JITTER_MS, from the port's random
 * source when it has one (as LiveKit's backoff_ms_for_attempt uses esp_random), else from the monotonic clock. */
static uint32_t start_jitter_ms(const onesay_agent_call_port_t *port) {
    const uint32_t value = port->random_u32 != NULL ? port->random_u32(port->context) : (uint32_t)(monotonic_us(port) / 1000U);
    return value % (ONESAY_AGENT_CALL_START_JITTER_MS + 1U);
}

/* Capture forwarders: your microphone, counted. */
static onesay_err_t capture_start(void *context) {
    const onesay_agent_call_capture_t *capture = context;
    return capture->firmware->start(capture->firmware->context);
}
static onesay_err_t capture_read(void *context, int16_t *samples, uint32_t sample_count, uint32_t timeout_ms) {
    onesay_agent_call_capture_t *capture = context;
    const onesay_err_t result = capture->firmware->read(capture->firmware->context, samples, sample_count, timeout_ms);
    if (result == ONESAY_OK) {
        atomic_fetch_add(&capture->reads, 1U);
        atomic_fetch_add(&capture->samples, sample_count);
    }
    return result;
}
static void capture_cancel(void *context) {
    const onesay_agent_call_capture_t *capture = context;
    capture->firmware->cancel(capture->firmware->context);
}
static void capture_stop(void *context) {
    const onesay_agent_call_capture_t *capture = context;
    capture->firmware->stop(capture->firmware->context);
}

/* Render forwarders: your firmware speaker, counted, with the write timing that measures the call. */
static onesay_err_t render_open(void *context, uint32_t sample_rate, uint8_t channels) {
    onesay_agent_call_render_t *render = context;
    const onesay_err_t result = render->firmware->open(render->firmware->context, sample_rate, channels);
    if (result == ONESAY_OK) {
        atomic_store(&render->sample_rate, sample_rate);
        atomic_store(&render->channels, channels);
        atomic_fetch_add(&render->opens, 1U);
    }
    return result;
}
static onesay_err_t render_write(void *context, const int16_t *samples, uint32_t frame_count, uint32_t pts_ms,
    uint32_t timeout_ms) {
    onesay_agent_call_render_t *render = context;
    const onesay_err_t result = render->firmware->write(render->firmware->context, samples, frame_count, pts_ms, timeout_ms);
    const uint32_t rate = (uint32_t)atomic_load(&render->sample_rate);
    if (result != ONESAY_OK || rate == 0U) return result;
    const uint64_t duration_us = (uint64_t)frame_count * 1000000U / rate;
    const uint64_t now = monotonic_us(render->port);
    const uint64_t last = atomic_load(&render->last_write_us);
    const uint64_t run = last != 0U && now - last < (uint64_t)ONESAY_AGENT_CALL_QUIET_GAP_MS * 1000U ?
        atomic_load(&render->run_us) + duration_us : duration_us;
    atomic_store(&render->run_us, run);
    if (run > atomic_load(&render->longest_run_us)) atomic_store(&render->longest_run_us, run);
    /* A content-free zero test; the samples are not measured further or kept. */
    const uint64_t count = (uint64_t)frame_count * atomic_load(&render->channels);
    bool audible = false;
    for (uint64_t i = 0U; samples != NULL && i < count && !audible; i++) audible = samples[i] != 0;
    if (audible) {
        atomic_fetch_add(&render->audible_us, duration_us);
        uint_fast64_t unset = 0U;
        (void)atomic_compare_exchange_strong(&render->first_audible_us, &unset, now != 0U ? now : 1U);
    }
    atomic_fetch_add(&render->writes, 1U);
    atomic_fetch_add(&render->frames, frame_count);
    atomic_fetch_add(&render->rendered_us, duration_us);
    atomic_store(&render->last_write_us, now != 0U ? now : 1U);
    return result;
}
static onesay_err_t render_latency(void *context, uint32_t *latency_ms) {
    const onesay_agent_call_render_t *render = context;
    return render->firmware->latency_ms(render->firmware->context, latency_ms);
}
static void render_cancel(void *context) {
    const onesay_agent_call_render_t *render = context;
    render->firmware->cancel(render->firmware->context);
}
static void render_close(void *context) {
    const onesay_agent_call_render_t *render = context;
    render->firmware->close(render->firmware->context);
}

void onesay_agent_call_mark_barge_in(onesay_agent_call_t *call) {
    if (call == NULL || call->port.monotonic_us == NULL) return;
    const uint64_t now = monotonic_us(&call->port);
    const uint64_t last = atomic_load(&call->render.last_write_us);
    if (now == 0U || last == 0U || now - last >= (uint64_t)ONESAY_AGENT_CALL_QUIET_GAP_MS * 1000U) return;
    uint_fast64_t expected = 0U;
    (void)atomic_compare_exchange_strong(&call->barge_in_us, &expected, now);
}

static bool terminated(const char *value, size_t capacity) {
    return memchr(value, '\0', capacity) != NULL;
}

/* Refused before any Control or network: complete firmware media with a declared echo-cancelled capture, an attested
 * Device-and-Agent-only Room and bounds within limits. Zero bounds select their defaults. */
static bool device_initiated(const onesay_agent_call_config_t *config) {
    return config->device_agent_profile[0] != '\0';
}

static onesay_err_t check_config(onesay_agent_call_config_t *config) {
    const onesay_rtc_capture_callbacks_t *capture = &config->capture;
    const onesay_rtc_render_callbacks_t *render = &config->render;
    if (!terminated(config->device_agent_profile, sizeof(config->device_agent_profile))) return ONESAY_ERR_INVALID_ARG;
    /* A device-initiated call carries none of the Human-started call's fields: no Room or
     * AppSession of its own, no Delegation renewal. */
    const bool started = device_initiated(config);
    if (started && (config->rtc_connection.room_id[0] != '\0' || config->rtc_connection.app_session_id[0] != '\0' ||
        config->rtc_connection_delegation_id != NULL || config->renew_rtc_connection != NULL)) return ONESAY_ERR_INVALID_ARG;
    /* The report publish belongs to the standing start only. */
    if (!started && config->load_device_secret != NULL) return ONESAY_ERR_INVALID_ARG;
    if (config->load_rtc_bearer == NULL || capture->start == NULL || capture->read == NULL || capture->cancel == NULL ||
        capture->stop == NULL || render->open == NULL || render->write == NULL || render->cancel == NULL ||
        render->close == NULL || !capture->echo_cancelled || !config->room_device_and_agent_only ||
        config->authorization_wait_ms > ONESAY_AGENT_CALL_AUTHORIZATION_WAIT_MAX_MS ||
        !terminated(config->source_id, sizeof(config->source_id)))
        return ONESAY_ERR_INVALID_ARG;
    if (config->authorization_wait_ms == 0U) config->authorization_wait_ms = ONESAY_AGENT_CALL_AUTHORIZATION_WAIT_DEFAULT_MS;
    return ONESAY_OK;
}

static onesay_err_t read_state(onesay_agent_call_t *call, onesay_rtc_state_t *state, onesay_rtc_binding_t *binding) {
    onesay_rtc_binding_t local = {0};
    onesay_rtc_binding_t *target = binding != NULL ? binding : &local;
    const onesay_err_t result = onesay_esp32_rtc_read_binding(call->session, target);
    if (result == ONESAY_OK) *state = target->state;
    erase(&local, sizeof(local));
    return result;
}

/* A native observation, not server authority or proof of remote playback. */
static onesay_err_t wait_connected(onesay_agent_call_t *call) {
    for (;;) {
        onesay_rtc_state_t state = ONESAY_RTC_PREPARED;
        onesay_err_t result = read_state(call, &state, NULL);
        if (result != ONESAY_OK) return result;
        const uint64_t elapsed_us = monotonic_us(&call->port) - call->connect_us;
        if (state == ONESAY_RTC_CONNECTED) {
            call->summary.connect_ms = (uint32_t)(elapsed_us / 1000U);
            return ONESAY_OK;
        }
        if (state == ONESAY_RTC_FAILED || state == ONESAY_RTC_CLOSED) return ONESAY_ERR_PROTOCOL;
        if (elapsed_us >= (uint64_t)ONESAY_AGENT_CALL_CONNECT_WAIT_MS * 1000U) return ONESAY_ERR_WIFI_UNAVAILABLE;
        result = call->port.wait(call->port.context, ONESAY_AGENT_CALL_POLL_MS);
        if (result != ONESAY_OK) return result;
    }
}

typedef struct {
    bool decided;
    onesay_agent_call_state_t state;
} barge_in_t;

/* After the first mark during rendering, the Agent counts as stopped once no write follows for 300 ms; the stop time is the
 * last write after the mark. A renderer that never goes quiet leaves the barge-in undecided (NOT_OBSERVED). */
static void observe_barge_in(onesay_agent_call_t *call, uint64_t now, barge_in_t *barge) {
    const uint64_t mark = atomic_load(&call->barge_in_us);
    if (barge->decided || mark == 0U) return;
    const uint64_t last = atomic_load(&call->render.last_write_us);
    /* The official thread may write after this loop read its clock; that is not quiet. */
    if (last >= now || now - last < (uint64_t)ONESAY_AGENT_CALL_QUIET_GAP_MS * 1000U) return;
    const uint32_t stop_ms = last > mark ? (uint32_t)((last - mark) / 1000U) : 0U;
    call->summary.barge_in_stop_ms = stop_ms;
    barge->state = stop_ms <= ONESAY_AGENT_CALL_BARGE_IN_MAX_MS ? ONESAY_AGENT_CALL_PASS : ONESAY_AGENT_CALL_FAIL;
    barge->decided = true;
}

/* The conversation itself: bounded polling until the button, the duration limit, the Agent going quiet, a media failure or
 * LiveKit's end of the connection. Returns the media failure, if any. */
static onesay_err_t converse(onesay_agent_call_t *call, barge_in_t *barge) {
    const onesay_agent_call_config_t *config = call->config;
    onesay_err_t media_error = ONESAY_OK;
    /* When LiveKit was last CONNECTED again after a reconnect (0 = none yet). */
    bool was_reconnecting = false;
    uint64_t reconnect_end_us = 0U;
    for (;;) {
        const uint64_t now = monotonic_us(&call->port);
        const uint64_t elapsed_us = now - call->connect_us;
        call->summary.call_ms = (uint32_t)(elapsed_us / 1000U);
        onesay_rtc_state_t state = ONESAY_RTC_PREPARED;
        const onesay_err_t read_result = read_state(call, &state, NULL);
        /* RECONNECTING, and the CONNECTING of its retries, is LiveKit's own bounded reconnect
         * (client-sdk-esp32 engine.c map_engine_state, handle_state_backoff). As in LiveKit's examples, the call waits through it and
         * goes on once LiveKit is CONNECTED again. */
        const bool reconnecting = read_result == ONESAY_OK && (state == ONESAY_RTC_RECONNECTING || state == ONESAY_RTC_CONNECTING);
        if (read_result != ONESAY_OK || (state != ONESAY_RTC_CONNECTED && !reconnecting)) {
            /* Only LiveKit's FAILED or DISCONNECTED (both ONESAY_RTC_FAILED), a closed session or an unreadable state ends the call:
             * ended with LiveKit's reason when it recorded one, else disconnected. */
            call->summary.end = ONESAY_AGENT_CALL_END_DISCONNECTED;
            onesay_rtc_failure_t failure = {0};
            if (state == ONESAY_RTC_FAILED && onesay_esp32_rtc_read_failure(call->session, &failure) == ONESAY_OK && failure.final) {
                call->summary.end = ONESAY_AGENT_CALL_END_ENDED;
                memcpy(call->summary.failure_reason, failure.reason, sizeof(call->summary.failure_reason));
                call->summary.failure_reason[sizeof(call->summary.failure_reason) - 1U] = '\0';
            }
            break;
        }
        if (reconnecting) {
            was_reconnecting = true;
        } else if (was_reconnecting) {
            was_reconnecting = false;
            reconnect_end_us = now;
        }
        onesay_rtc_media_status_t media = {.capture = ONESAY_OK, .render = ONESAY_OK};
        /* While LiveKit reconnects, its media pipeline is being rebuilt; media is judged again once CONNECTED. */
        if (!reconnecting && onesay_esp32_rtc_read_media_status(call->session, &media) == ONESAY_OK &&
            (media.capture != ONESAY_OK || media.render != ONESAY_OK)) {
            media_error = media.render != ONESAY_OK ? media.render : media.capture;
            call->summary.end = ONESAY_AGENT_CALL_END_MEDIA_FAILURE;
            break;
        }
        observe_barge_in(call, now, barge);
        if (config->end_requested != NULL && config->end_requested(config->end_context)) {
            call->summary.end = ONESAY_AGENT_CALL_END_BUTTON;
            break;
        }
        const uint64_t last = atomic_load(&call->render.last_write_us);
        /* A write later than this loop's clock is not idle, and would wrap the difference. 0 is off (no time gates). */
        /* No Agent audio arrives while LiveKit reconnects, which is not the Agent going quiet. The
         * quiet is counted from the later of the last render write and the reconnect's end. */
        const uint64_t idle_from = last > reconnect_end_us ? last : reconnect_end_us;
        if (!reconnecting && config->agent_idle_end_ms != 0U && last != 0U && now > idle_from &&
            now - idle_from >= (uint64_t)config->agent_idle_end_ms * 1000U) {
            call->summary.end = ONESAY_AGENT_CALL_END_AGENT_IDLE;
            break;
        }
        if (call->port.wait(call->port.context, ONESAY_AGENT_CALL_POLL_MS) != ONESAY_OK) {
            call->summary.end = ONESAY_AGENT_CALL_END_DISCONNECTED;
            break;
        }
    }
    return media_error;
}

/* The ends this device did not cause itself - LiveKit ended the call (ENDED, whatever its reason) or
 * the native connection was lost for good (DISCONNECTED: LiveKit gave up, a reconnect was refused, the session closed). OneSay owns why
 * such a call ended; the device's own ends (button, Agent idle, media or setup failure) need no read. Typed end values
 * only; LiveKit's reason string is reported, never compared. DISCONNECTED also covers the port's wait failing (a local fault); that
 * end reads once too, which costs one GET and tells nothing wrong. */
static bool server_side_end(onesay_agent_call_end_t end) {
    return end == ONESAY_AGENT_CALL_END_ENDED || end == ONESAY_AGENT_CALL_END_DISCONNECTED;
}

/* A device-initiated call that ended on the server or network side reads its call once, so the result
 * line says why. The bearer was erased before the conversation; it is loaded again for this one request and erased at once. No
 * retry: a failed read leaves the end and the result line as they are. */
static void read_end_reason(onesay_agent_call_t *call) {
    onesay_agent_call_config_t *config = call->config;
    if (!device_initiated(config) || !server_side_end(call->summary.end)) return;
    onesay_err_t result = config->load_rtc_bearer(config->rtc_bearer_context, call->bearer, sizeof(call->bearer), &call->bearer_length);
    onesay_device_agent_call_t read = {0};
    if (result == ONESAY_OK && call->bearer_length > 0U && call->bearer_length <= sizeof(call->bearer))
        result = onesay_esp32_device_agent_call_read(&call->control, call->bearer, call->bearer_length, config->rtc_control.device_id,
            &read);
    else result = ONESAY_ERR_AUTH;
    erase(call->bearer, sizeof(call->bearer));
    call->bearer_length = 0U;
    if (result != ONESAY_OK) return;
    call->summary.call_read = true;
    call->summary.call_state = read.state;
    call->summary.end_reason = read.end_reason;
}

/* A 5xx that decoded as retryable, or that did not decode at all (a plain 500); a refusal, a lost connection or a local error is final. */
static bool server_retryable(onesay_agent_call_t *call) {
    const onesay_esp32_control_error_t error = onesay_esp32_control_last_error(&call->control);
    return error.http_status >= 500 && error.http_status <= 599 && (error.code[0] == '\0' || error.retryable);
}

static onesay_err_t release(onesay_agent_call_t *call) {
    onesay_err_t result = ONESAY_OK;
    for (uint32_t attempt = 0U; call->session != NULL && attempt < ONESAY_AGENT_CALL_CLOSE_ATTEMPTS; attempt++) {
        if (attempt > 0U && call->port.wait(call->port.context, ONESAY_AGENT_CALL_CLOSE_RETRY_MS) != ONESAY_OK) break;
        result = onesay_esp32_rtc_close(&call->session);
    }
    if (call->session != NULL) return result != ONESAY_OK ? result : ONESAY_ERR_PROTOCOL;
    if (call->control.initialized) {
        result = onesay_esp32_control_deinit(&call->control);
        if (result != ONESAY_OK) return result;
    }
    return ONESAY_OK;
}

/* A 202 means the Room is still being prepared, and its key only replays that answer. So the next attempt has a new key and that
 * key's own Delegation, from your firmware. A retryable 5xx committed nothing and released its lease, so it needs neither and repeats the current key. They share
 * one bound. Nothing past this step runs until one succeeds, so no Agent and no envelope are at stake. */
static bool copy_text(char *output, size_t capacity, const char *value) {
    const char *end = memchr(value, '\0', capacity);
    if (end == NULL) return false;
    memcpy(output, value, (size_t)(end - value) + 1U);
    return true;
}

/* Publish the Device's capability report right before the start, so the
 * AppSession admission sees a fresh one (300 s). The long-lived secret lives on the heap only for this one exchange and is erased. */
static onesay_err_t publish_report(onesay_agent_call_t *call) {
    onesay_agent_call_config_t *config = call->config;
    uint8_t *secret = calloc(1U, ONESAY_MAX_DEVICE_SECRET_BYTES);
    if (secret == NULL) return ONESAY_ERR_NO_MEMORY;
    size_t length = 0U;
    onesay_err_t result = config->load_device_secret(config->device_secret_context, secret, ONESAY_MAX_DEVICE_SECRET_BYTES, &length);
    if (result == ONESAY_OK && (length == 0U || length > ONESAY_MAX_DEVICE_SECRET_BYTES)) result = ONESAY_ERR_AUTH;
    if (result == ONESAY_OK) result = onesay_esp32_control_publish_capabilities(&call->control, secret, length, true);
    erase(secret, ONESAY_MAX_DEVICE_SECRET_BYTES);
    free(secret);
    return result;
}

/* Best effort and measured on its own. Within your firmware's 240 s cache
 * nothing is published; otherwise one publish, its time on the report line, and a failure kept in report_error/report_code without
 * stopping the start: the service's admission is the authority (409 application_incompatible), and a transient 5xx or a registry
 * digest the firmware does not have yet must not block a call the service would admit. */
static void refresh_report(onesay_agent_call_t *call) {
    onesay_agent_call_config_t *config = call->config;
    uint64_t *cache = config->report_published_us;
    const uint64_t now = monotonic_us(&call->port);
    char line[sizeof(ONESAY_AGENT_CALL_REPORT_PREFIX) + 48U];
    if (cache != NULL && *cache != 0U && now >= *cache && now - *cache < (uint64_t)ONESAY_AGENT_CALL_REPORT_REUSE_MS * 1000U) {
        if (call->port.print_line != NULL && snprintf(line, sizeof(line), "%scached age_s=%lu", ONESAY_AGENT_CALL_REPORT_PREFIX,
                (unsigned long)((now - *cache) / 1000000U)) > 0)
            call->port.print_line(call->port.context, line);
        return;
    }
    const onesay_err_t result = publish_report(call);
    if (call->port.print_line != NULL && snprintf(line, sizeof(line), "%sreport_ms=%lu error=%d", ONESAY_AGENT_CALL_REPORT_PREFIX,
            (unsigned long)((monotonic_us(&call->port) - now) / 1000U), (int)result) > 0)
        call->port.print_line(call->port.context, line);
    if (result == ONESAY_OK) {
        if (cache != NULL) *cache = now;
        return;
    }
    call->summary.report_error = result;
    if (call->control.initialized) {
        const onesay_esp32_control_error_t last = onesay_esp32_control_last_error(&call->control);
        const size_t length = bounded_length(last.code, sizeof(last.code));
        if (length > 0U && length < sizeof(call->summary.report_code)) {
            memcpy(call->summary.report_code, last.code, length);
            call->summary.report_code[length] = '\0';
        }
    }
}

/* The device-initiated call's one start (LiveKit's single token request): the SDK makes one
 * startDeviceAgentCall per attempt. A 202 (the Room's native runtime is preparing) and a retryable 5xx are tried again; your firmware's
 * key callback gives each attempt a new key and the service continues the Device's one unfinished call. Any other answer
 * (delegation_required, delegation_revoked, grant_missing, ...) ends it.
 * The waits have the shape of LiveKit's backoff_ms_for_attempt (client-sdk-esp32
 * core/utils.c): the first is the server's retry_after_ms when the 202 carried one, else 100 ms; each later one doubles, capped
 * at 5 s; each adds 0-100 ms of jitter; nine attempts in all. The worst case of the eight waits is 16.3 s without a hint,
 * 22.75 s with a 250 ms hint and 40 s with a 5,000 ms hint, plus at most 0.8 s of jitter. */
static onesay_err_t start_call(onesay_agent_call_t *call) {
    onesay_agent_call_config_t *config = call->config;
    onesay_action_device_agent_call_start_input_t input = {0};
    if (!copy_text(input.device_id, sizeof(input.device_id), config->rtc_control.device_id) ||
        !copy_text(input.environment_id, sizeof(input.environment_id), config->rtc_control.environment_id) ||
        !copy_text(input.agent_profile, sizeof(input.agent_profile), config->device_agent_profile) ||
        !copy_text(input.source_id.value, sizeof(input.source_id.value), config->source_id)) return ONESAY_ERR_INVALID_ARG;
    input.source_id.has_value = true;
    if (config->load_device_secret != NULL) refresh_report(call);
    /* Start_ms is the start alone; the publish has its own line. */
    const uint64_t started_us = monotonic_us(&call->port);
    uint32_t wait_ms = ONESAY_AGENT_CALL_START_RETRY_MS;
    uint32_t attempt = 1U;
    onesay_err_t result;
    for (; ; attempt++) {
        result = onesay_esp32_device_agent_call_start(&call->control, call->bearer, call->bearer_length, &input,
            call->port.now_unix_ms(call->port.context), &call->session);
        if (result == ONESAY_OK || attempt >= ONESAY_AGENT_CALL_START_ATTEMPTS ||
            !(result == ONESAY_ERR_RESOURCE_BUSY || server_retryable(call))) break;
        if (attempt == 1U) {
            const uint32_t hint_ms = onesay_esp32_control_last_retry_after_ms(&call->control);
            if (hint_ms != 0U) wait_ms = hint_ms;
        }
        if (call->port.wait(call->port.context, wait_ms + start_jitter_ms(&call->port)) != ONESAY_OK) break;
        wait_ms = wait_ms * 2U > ONESAY_AGENT_CALL_PREPARE_RETRY_MAX_MS ? ONESAY_AGENT_CALL_PREPARE_RETRY_MAX_MS : wait_ms * 2U;
    }
    /* The first latency segment (start request -> the answer with the join material), content-free. */
    if (result == ONESAY_OK && call->port.print_line != NULL) {
        char line[sizeof(ONESAY_AGENT_CALL_START_PREFIX) + 48U];
        if (snprintf(line, sizeof(line), "%sstart_ms=%lu attempts=%lu", ONESAY_AGENT_CALL_START_PREFIX,
            (unsigned long)((monotonic_us(&call->port) - started_us) / 1000U), (unsigned long)attempt) > 0)
            call->port.print_line(call->port.context, line);
    }
    erase(&input, sizeof(input));
    return result;
}

static onesay_err_t prepare(onesay_agent_call_t *call) {
    onesay_agent_call_config_t *config = call->config;
    if (device_initiated(config)) return start_call(call);
    const char *delegation = config->rtc_connection_delegation_id;
    uint32_t wait_ms = ONESAY_AGENT_CALL_PREPARE_RETRY_MS;
    onesay_err_t result;
    for (uint32_t attempt = 1U; ; attempt++) {
        result = onesay_esp32_rtc_prepare(&call->control, call->bearer, call->bearer_length, &config->rtc_connection, delegation, &call->session);
        const bool preparing = result == ONESAY_ERR_RESOURCE_BUSY;
        if (result == ONESAY_OK || attempt >= ONESAY_AGENT_CALL_PREPARE_ATTEMPTS ||
            !(preparing ? config->renew_rtc_connection != NULL : server_retryable(call))) break;
        /* Still six attempts, since each retry here renews the Delegation with its own Consent (the
         * calling application bounds those at five). The first wait is the larger of the server's retry_after_ms and 1 s, so the window
         * (1, 2, 4, 5 and 5 s, 17 s, or longer with a longer hint) never ends a person-started call sooner than before. */
        if (attempt == 1U) {
            const uint32_t hint_ms = onesay_esp32_control_last_retry_after_ms(&call->control);
            if (hint_ms > wait_ms) wait_ms = hint_ms;
        }
        if (call->port.wait(call->port.context, wait_ms) != ONESAY_OK) break;
        wait_ms = wait_ms * 2U > ONESAY_AGENT_CALL_PREPARE_RETRY_MAX_MS ? ONESAY_AGENT_CALL_PREPARE_RETRY_MAX_MS : wait_ms * 2U;
        if (!preparing) continue;
        size_t length = 0U;
        erase(call->delegation_id, sizeof(call->delegation_id));
        result = config->renew_rtc_connection(config->renew_context, &config->rtc_connection, config->authorization_wait_ms, call->delegation_id,
            sizeof(call->delegation_id), &length);
        if (result == ONESAY_OK && (length >= sizeof(call->delegation_id) || memchr(call->delegation_id, '\0', length) != NULL)) result = ONESAY_ERR_INVALID_ARG;
        if (result != ONESAY_OK) break;
        call->delegation_id[length] = '\0';
        delegation = length > 0U ? call->delegation_id : NULL;
    }
    erase(call->delegation_id, sizeof(call->delegation_id));
    return result;
}

static void run_call(onesay_agent_call_t *call) {
    onesay_agent_call_config_t *config = call->config;
    onesay_err_t result = config->load_rtc_bearer(config->rtc_bearer_context, call->bearer, sizeof(call->bearer),
        &call->bearer_length);
    if (result == ONESAY_OK && (call->bearer_length == 0U || call->bearer_length > sizeof(call->bearer))) result = ONESAY_ERR_AUTH;
    record(call, ONESAY_AGENT_CALL_STEP_BEARER, result);
    if (result == ONESAY_OK) {
        result = onesay_esp32_control_init(&call->control, &config->rtc_control);
        if (result == ONESAY_OK) result = prepare(call);
        record(call, ONESAY_AGENT_CALL_STEP_PREPARE, result);
    }
    const bool started = device_initiated(config);
    if (result == ONESAY_OK && config->prepare_rpc != NULL) {
        /* Your firmware's RPC handlers, on the prepared session before connect_audio. Its result is your firmware's: the
         * call goes on without RPC methods when it fails. */
        (void)config->prepare_rpc(config->prepare_rpc_context, call->session);
    }
    if (result == ONESAY_OK) {
        onesay_rtc_audio_config_t audio = {0};
        memcpy(audio.source_id, config->source_id, sizeof(audio.source_id));
        audio.capture = (onesay_rtc_capture_callbacks_t){.context = &call->capture, .start = capture_start, .read = capture_read,
            .cancel = capture_cancel, .stop = capture_stop, .echo_cancelled = config->capture.echo_cancelled};
        audio.render = (onesay_rtc_render_callbacks_t){.context = &call->render, .open = render_open, .write = render_write,
            .latency_ms = config->render.latency_ms != NULL ? render_latency : NULL, .cancel = render_cancel,
            .close = render_close};
        audio.now_unix_ms = call->port.now_unix_ms;
        audio.clock_context = call->port.context;
        audio.require_echo_cancelled = true;
        call->connect_us = monotonic_us(&call->port);
        /* A device-initiated call joins on the start's own publication, with no Control request and nothing for the owner. */
        if (started) result = onesay_esp32_device_agent_call_connect_audio(call->session, &audio);
        /* From SDK 0.1.10 the microphone is LiveKit's own, covered by the connection: no publication Delegation or ID. */
        else result = onesay_esp32_rtc_connect_audio(call->session, &call->control, call->bearer, call->bearer_length, &audio);
        erase(&audio, sizeof(audio));
        record(call, ONESAY_AGENT_CALL_STEP_CONNECT_AUDIO, result);
    }
    if (result == ONESAY_OK) {
        result = wait_connected(call);
        record(call, ONESAY_AGENT_CALL_STEP_CONNECTED, result);
    }
    /* After CONNECTED the Device asks Control nothing, in both kinds of call: LiveKit's own subscription (client-sdk-esp32
     * core/engine.c subscribe_tracks) delivers the Agent's output under the join token's canSubscribe, as LiveKit's own clients
     * do. The Device makes no subscription request. */
    if (result == ONESAY_OK) measure_heap(call, ONESAY_AGENT_CALL_HEAP_CONNECTED);
    /* The SDK borrows the bearer per call and connect_audio was the last one. */
    erase(call->bearer, sizeof(call->bearer));
    call->bearer_length = 0U;
    if (result == ONESAY_OK) {
        barge_in_t barge = {0};
        const onesay_err_t media_error = converse(call, &barge);
        call->summary.render_ms = (uint32_t)(atomic_load(&call->render.rendered_us) / 1000U);
        call->summary.audible_render_ms = (uint32_t)(atomic_load(&call->render.audible_us) / 1000U);
        record(call, ONESAY_AGENT_CALL_STEP_RENDER, media_error != ONESAY_OK ? media_error :
            call->summary.audible_render_ms > ONESAY_AGENT_CALL_MIN_RENDER_MS ? ONESAY_OK : ONESAY_ERR_WIFI_UNAVAILABLE);
        if (barge.decided) record(call, ONESAY_AGENT_CALL_STEP_BARGE_IN,
            barge.state == ONESAY_AGENT_CALL_PASS ? ONESAY_OK : ONESAY_ERR_PROTOCOL);
        else if (atomic_load(&call->barge_in_us) != 0U)
            call->summary.state[ONESAY_AGENT_CALL_STEP_BARGE_IN] = ONESAY_AGENT_CALL_NOT_OBSERVED;
        /* After the RENDER and BARGE_IN records, so a failed read's Control code never
         * becomes another step's server_error; before release, which closes Control. */
        read_end_reason(call);
    } else call->summary.end = ONESAY_AGENT_CALL_END_SETUP_FAILURE;
    record(call, ONESAY_AGENT_CALL_STEP_RELEASE, release(call));
}

static void copy_counters(onesay_agent_call_t *call) {
    call->summary.capture_reads = (uint32_t)atomic_load(&call->capture.reads);
    call->summary.capture_samples = (uint32_t)atomic_load(&call->capture.samples);
    call->summary.render_opens = (uint32_t)atomic_load(&call->render.opens);
    call->summary.render_writes = (uint32_t)atomic_load(&call->render.writes);
    call->summary.render_frames = (uint32_t)atomic_load(&call->render.frames);
    call->summary.render_ms = (uint32_t)(atomic_load(&call->render.rendered_us) / 1000U);
    call->summary.audible_render_ms = (uint32_t)(atomic_load(&call->render.audible_us) / 1000U);
    call->summary.longest_render_run_ms = (uint32_t)(atomic_load(&call->render.longest_run_us) / 1000U);
    const uint64_t first_audible = atomic_load(&call->render.first_audible_us);
    call->summary.first_audible_measured = first_audible != 0U && first_audible >= call->connect_us;
    call->summary.first_audible_ms = call->summary.first_audible_measured ?
        (uint32_t)((first_audible - call->connect_us) / 1000U) : 0U;
}

static onesay_err_t finish(onesay_agent_call_t *call) {
    copy_counters(call);
    measure_heap(call, ONESAY_AGENT_CALL_HEAP_END);
    if (call->port.stack_high_water_bytes != NULL)
        call->summary.stack_high_water_bytes = call->port.stack_high_water_bytes(call->port.context);
    call->summary.retained = call->session != NULL || call->control.initialized;
    onesay_err_t first = ONESAY_OK;
    bool pass = !call->summary.retained;
    for (size_t step = 0U; step < ONESAY_AGENT_CALL_STEP_COUNT; step++) {
        const onesay_agent_call_state_t state = call->summary.state[step];
        if (state == ONESAY_AGENT_CALL_PASS || (step == ONESAY_AGENT_CALL_STEP_BARGE_IN && state == ONESAY_AGENT_CALL_NOT_RUN &&
            call->config->barge_in_optional)) continue;
        pass = false;
        if (first == ONESAY_OK && state == ONESAY_AGENT_CALL_FAIL) first = call->summary.error[step];
    }
    call->summary.pass = pass;
    return pass ? ONESAY_OK : first != ONESAY_OK ? first : ONESAY_ERR_PROTOCOL;
}

onesay_err_t onesay_agent_call_run(onesay_agent_call_t *call, onesay_agent_call_configure_fn configure,
    onesay_agent_call_config_t *config, const onesay_agent_call_port_t *port) {
    if (call == NULL || configure == NULL || config == NULL || port == NULL || port->wait == NULL ||
        port->monotonic_us == NULL || port->now_unix_ms == NULL || call->session != NULL || call->control.initialized)
        return ONESAY_ERR_INVALID_ARG;
    erase(call, sizeof(*call));
    call->port = *port;
    call->config = config;
    call->capture.port = &call->port;
    call->capture.firmware = &config->capture;
    call->render.port = &call->port;
    call->render.firmware = &config->render;
    memset(config, 0, sizeof(*config));
    onesay_err_t result = configure(config);
    if (result == ONESAY_OK) result = check_config(config);
    record(call, ONESAY_AGENT_CALL_STEP_CONFIGURE, result);
    /* After firmware network bring-up and before any SDK allocation. */
    measure_heap(call, ONESAY_AGENT_CALL_HEAP_START);
    if (result == ONESAY_OK) run_call(call);
    else call->summary.end = ONESAY_AGENT_CALL_END_SETUP_FAILURE;
    return finish(call);
}

onesay_err_t onesay_agent_call_retry_release(onesay_agent_call_t *call) {
    if (call == NULL) return ONESAY_ERR_INVALID_ARG;
    const onesay_err_t result = call->session != NULL || call->control.initialized ? release(call) : ONESAY_OK;
    call->summary.retained = call->session != NULL || call->control.initialized;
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

static const char *const step_names[ONESAY_AGENT_CALL_STEP_COUNT] = {"configure", "bearer", "prepare",
    "connect_audio", "connected", "render", "barge_in", "release"};
static const char *const heap_names[ONESAY_AGENT_CALL_HEAP_POINTS] = {"start", "connected", "end"};

static const char *state_name(onesay_agent_call_state_t state) {
    switch (state) {
        case ONESAY_AGENT_CALL_PASS: return "pass";
        case ONESAY_AGENT_CALL_FAIL: return "fail";
        case ONESAY_AGENT_CALL_NOT_OBSERVED: return "not_observed";
        default: return "not_run";
    }
}

static const char *end_name(onesay_agent_call_end_t end) {
    switch (end) {
        case ONESAY_AGENT_CALL_END_SETUP_FAILURE: return "setup_failure";
        case ONESAY_AGENT_CALL_END_BUTTON: return "button";
        case ONESAY_AGENT_CALL_END_MAX_DURATION: return "max_duration";
        case ONESAY_AGENT_CALL_END_AGENT_IDLE: return "agent_idle";
        case ONESAY_AGENT_CALL_END_MEDIA_FAILURE: return "media_failure";
        case ONESAY_AGENT_CALL_END_DISCONNECTED: return "disconnected";
        case ONESAY_AGENT_CALL_END_CONNECTION_EXPIRED: return "connection_expired";
        case ONESAY_AGENT_CALL_END_ENDED: return "ended";
        default: return "none";
    }
}

/* GetDeviceAgentCall's wire names. */
static const char *call_state_name(onesay_device_agent_call_state_t state) {
    switch (state) {
        case ONESAY_DEVICE_AGENT_CALL_STARTING: return "starting";
        case ONESAY_DEVICE_AGENT_CALL_READY: return "ready";
        case ONESAY_DEVICE_AGENT_CALL_EXECUTING: return "executing";
        case ONESAY_DEVICE_AGENT_CALL_ENDED: return "ended";
        default: return "none";
    }
}
static const char *call_end_reason_name(onesay_device_agent_call_end_reason_t reason) {
    switch (reason) {
        case ONESAY_DEVICE_AGENT_CALL_END_REASON_BUDGET_EXCEEDED: return "budget_exceeded";
        case ONESAY_DEVICE_AGENT_CALL_END_REASON_QUOTA_EXCEEDED: return "quota_exceeded";
        case ONESAY_DEVICE_AGENT_CALL_END_REASON_DELEGATION_REVOKED: return "delegation_revoked";
        case ONESAY_DEVICE_AGENT_CALL_END_REASON_DELEGATION_REQUIRED: return "delegation_required";
        case ONESAY_DEVICE_AGENT_CALL_END_REASON_GRANT_MISSING: return "grant_missing";
        case ONESAY_DEVICE_AGENT_CALL_END_REASON_HORIZON: return "horizon";
        case ONESAY_DEVICE_AGENT_CALL_END_REASON_NOT_JOINED: return "not_joined";
        default: return "ended";
    }
}

onesay_err_t onesay_agent_call_format_summary(const onesay_agent_call_summary_t *summary, char *output, size_t capacity,
    size_t *length) {
    if (summary == NULL || output == NULL || capacity == 0U || length == NULL) return ONESAY_ERR_INVALID_ARG;
    writer_t writer = {.output = output, .capacity = capacity};
    output[0] = '\0';
    *length = 0U;
    put(&writer, "%s{\"schema_version\":%u,\"pass\":%s,\"end\":\"%s\",", ONESAY_AGENT_CALL_SUMMARY_PREFIX,
        ONESAY_AGENT_CALL_SCHEMA_VERSION, summary->pass ? "true" : "false", end_name(summary->end));
    /* LiveKit's reason names are fixed words (letters and spaces), so they need no JSON escaping; anything else is left out. */
    bool plain_reason = summary->failure_reason[0] != '\0';
    for (size_t i = 0U; plain_reason && i < sizeof(summary->failure_reason) && summary->failure_reason[i] != '\0'; i++) {
        const char c = summary->failure_reason[i];
        plain_reason = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == ' ';
    }
    if (plain_reason) put(&writer, "\"failure_reason\":\"%.31s\",", summary->failure_reason);
    /* The names are the contract's closed sets, so they need no escaping. */
    if (summary->call_read) {
        put(&writer, "\"call_state\":\"%s\",", call_state_name(summary->call_state));
        if (summary->end_reason != ONESAY_DEVICE_AGENT_CALL_END_REASON_NONE)
            put(&writer, "\"end_reason\":\"%s\",", call_end_reason_name(summary->end_reason));
    }
    /* Public error codes are lower-case words with digits and underscores; anything else is left out (no escaping needed). */
    bool plain_code = summary->server_error[0] != '\0';
    for (size_t i = 0U; plain_code && i < sizeof(summary->server_error) && summary->server_error[i] != '\0'; i++) {
        const char c = summary->server_error[i];
        plain_code = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    }
    if (plain_code) put(&writer, "\"server_error\":\"%.47s\",", summary->server_error);
    /* A failed best-effort publish, beside the start's own result. */
    if (summary->report_error != ONESAY_OK) {
        put(&writer, "\"report_error\":%d,", (int)summary->report_error);
        bool plain_report = summary->report_code[0] != '\0';
        for (size_t i = 0U; plain_report && i < sizeof(summary->report_code) && summary->report_code[i] != '\0'; i++) {
            const char c = summary->report_code[i];
            plain_report = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        }
        if (plain_report) put(&writer, "\"report_code\":\"%.47s\",", summary->report_code);
    }
    put(&writer, "\"steps\":[");
    for (size_t step = 0U; step < ONESAY_AGENT_CALL_STEP_COUNT; step++)
        put(&writer, "%s{\"id\":\"%s\",\"state\":\"%s\",\"error\":%d}", step == 0U ? "" : ",", step_names[step],
            state_name(summary->state[step]), (int)summary->error[step]);
    put(&writer, "],\"heap\":{");
    for (size_t point = 0U; point < ONESAY_AGENT_CALL_HEAP_POINTS; point++) {
        const onesay_agent_call_heap_t *heap = &summary->heap[point];
        if (!summary->heap_measured[point]) put(&writer, "%s\"%s\":null", point == 0U ? "" : ",", heap_names[point]);
        else put(&writer, "%s\"%s\":{\"free_internal\":%lu,\"free_spiram\":%lu,\"minimum_free_internal\":%lu,"
            "\"largest_internal_block\":%lu}", point == 0U ? "" : ",", heap_names[point], (unsigned long)heap->free_internal,
            (unsigned long)heap->free_spiram, (unsigned long)heap->minimum_free_internal,
            (unsigned long)heap->largest_internal_block);
    }
    put(&writer, "},\"call\":{\"connect_ms\":%lu,\"call_ms\":%lu,\"capture_reads\":%lu,\"capture_samples\":%lu,"
        "\"render_opens\":%lu,\"render_writes\":%lu,\"render_frames\":%lu,\"render_ms\":%lu,\"audible_render_ms\":%lu,"
        "\"longest_render_run_ms\":%lu,",
        (unsigned long)summary->connect_ms, (unsigned long)summary->call_ms, (unsigned long)summary->capture_reads,
        (unsigned long)summary->capture_samples, (unsigned long)summary->render_opens, (unsigned long)summary->render_writes,
        (unsigned long)summary->render_frames, (unsigned long)summary->render_ms, (unsigned long)summary->audible_render_ms,
        (unsigned long)summary->longest_render_run_ms);
    if (summary->first_audible_measured) put(&writer, "\"first_audible_ms\":%lu},", (unsigned long)summary->first_audible_ms);
    else put(&writer, "\"first_audible_ms\":null},");
    put(&writer, "\"barge_in\":\"%s\",\"barge_in_stop_ms\":%lu,\"stack_high_water_bytes\":%lu,\"retained\":%s}",
        state_name(summary->state[ONESAY_AGENT_CALL_STEP_BARGE_IN]), (unsigned long)summary->barge_in_stop_ms,
        (unsigned long)summary->stack_high_water_bytes, summary->retained ? "true" : "false");
    if (writer.overflow) {
        erase(output, capacity);
        return ONESAY_ERR_BUFFER_OVERFLOW;
    }
    *length = writer.length;
    return ONESAY_OK;
}

/* Your firmware supplies the bearer, IDs, the media callbacks, trust/UTC and a connected network. */
__attribute__((weak)) onesay_err_t onesay_agent_call_configure(onesay_agent_call_config_t *config) {
    (void)config;
    return ONESAY_ERR_AUTH;
}

/* One call unless your firmware waits for its own trigger, such as a button, and returns true. */
__attribute__((weak)) bool onesay_agent_call_wait_next_call(void) {
    return false;
}
