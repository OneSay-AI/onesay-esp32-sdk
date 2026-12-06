#include "native.h"
#include "../protocol/json.h"
#include <string.h>

/* The callbacks and IDs every audio join needs, checked before any request or clock read. */
static bool audio_config_valid(const onesay_esp32_rtc_t *session, const onesay_rtc_audio_config_t *config) {
    return session->admission.capabilities.audio &&
        config->now_unix_ms && config->capture.start && config->capture.read &&
        config->capture.cancel && config->capture.stop && config->render.open &&
        config->render.write && config->render.cancel && config->render.close &&
        memchr(config->delegation_id, '\0', sizeof(config->delegation_id)) != NULL &&
        (!config->delegation_id[0] || onesay_json_valid_resource_id(config->delegation_id, "dlg_")) &&
        memchr(config->source_id, '\0', sizeof(config->source_id)) != NULL &&
        onesay_json_valid_resource_id(config->source_id, "src_");
}

static onesay_err_t join_failed(onesay_esp32_rtc_t *session, onesay_err_t result) {
    atomic_store(&session->state, ONESAY_RTC_FAILED);
    onesay_json_secure_zero(&session->admission.connection_material,
        sizeof(session->admission.connection_material));
    onesay_rtc_pcm_source_cancel(session->capture);
    onesay_rtc_pcm_render_cancel(session->renderer);
    /* The explicit joined close path owns disposal; failure is never effective revocation. */
    return result;
}

/* The official capture/render owners and exactly one native connect, which publishes the microphone through LiveKit's own publish:
 * both prepared sessions and sessions started by startDeviceAgentCall publish LiveKit's default microphone
 * (CONFIG_LK_PUB_AUDIO_TRACK_NAME, source MICROPHONE) under the join token's grants; the service matches the track by participant
 * identity and source MICROPHONE. */
static onesay_err_t join_publication(onesay_esp32_rtc_t *session, const onesay_rtc_audio_config_t *copied,
    uint64_t initial_now, bool bound) {
    /* The board's clock bounds no material. As LiveKit's clients, the SDK hands the
     * material to LiveKit and the servers judge its time (livekit-server verifies the token's exp with its own clock and a one-minute
     * leeway, livekit/protocol auth/verifier.go); a callback answering 0 is a configuration fault. */
    (void)initial_now;
    const uint64_t current_now = copied->now_unix_ms(copied->clock_context);
    if (!current_now || (bound && !onesay_rtc_expiry_valid(session->publication.binding_material.expires_at)))
        return join_failed(session, ONESAY_ERR_INVALID_ARG);
    onesay_err_t result = onesay_rtc_pcm_source_create(&copied->capture, &session->capture);
    if (result != ONESAY_OK) return join_failed(session, result);
    result = onesay_rtc_pcm_render_create(&copied->render, &session->renderer);
    if (result != ONESAY_OK) return join_failed(session, result);
    const onesay_rtc_native_audio_t audio = {
        .capturer = onesay_rtc_pcm_source_handle(session->capture),
        .renderer = onesay_rtc_pcm_render_handle(session->renderer),
        .sample_rate = 16000U, .channel_count = 1U
    };
    /* No client clock or callback is an authorization boundary: the clock is read for the native connect only. */
    const uint64_t connect_now = copied->now_unix_ms(copied->clock_context);
    if (!connect_now) return join_failed(session, ONESAY_ERR_INVALID_ARG);
    result = onesay_rtc_native_connect(session, &audio, connect_now);
    return result == ONESAY_OK ? result : join_failed(session, result);
}

/* Compose existing owners only. From 0.1.10 no Control request is made: the microphone is
 * the one covered by the connection at mint (the Source the owner named in the connection's Delegation), which LiveKit publishes at
 * connect under the join token's grants, as LiveKit's clients do; config->source_id and delegation_id are checked for form only.
 * Official capture/render and Room own media, clocks and native reconnect. */
onesay_err_t onesay_esp32_rtc_connect_audio(onesay_esp32_rtc_t *session,
    onesay_esp32_control_context_t *control, const uint8_t *bearer, size_t bearer_length,
    const onesay_rtc_audio_config_t *config) {
    /* A started session has publication_attempted set: its publication is already admitted. */
    if (!session || !control || !control->initialized || !config || !bearer ||
        !bearer_length || bearer_length > ONESAY_CONTROL_ACCESS_TOKEN_BYTES ||
        session->publication_attempted || session->connect_attempted || session->room ||
        atomic_load(&session->closed) || !audio_config_valid(session, config)) return ONESAY_ERR_INVALID_ARG;
    /* A conversation without a declared echo-cancelled capture is refused before any request. */
    if (config->require_echo_cancelled && !config->capture.echo_cancelled) return ONESAY_ERR_AUDIO_CAPTURE;
    const onesay_rtc_audio_config_t copied = *config;
    /* The connection material's presence and form, not its time (the server's to judge). */
    const uint64_t initial_now = copied.now_unix_ms(copied.clock_context);
    if (!initial_now || !onesay_rtc_expiry_valid(session->admission.connection_material.expires_at))
        return ONESAY_ERR_INVALID_ARG;

    /* One attempt: never another native attempt or a new generation. */
    session->publication_attempted = true;
    return join_publication(session, &copied, initial_now, false);
}

/* The started join. The admission and the publication came from one startDeviceAgentCall,
 * so no Control request is made; the same media owners and the same single native connect run on them. */
onesay_err_t onesay_esp32_device_agent_call_connect_audio(onesay_esp32_rtc_t *session,
    const onesay_rtc_audio_config_t *config) {
    if (!session || !config || !session->started_call || session->connect_attempted || session->room ||
        atomic_load(&session->closed) || !session->publication.publication_id[0] ||
        !audio_config_valid(session, config) || config->delegation_id[0] ||
        strcmp(config->source_id, session->publication.source_id) != 0) return ONESAY_ERR_INVALID_ARG;
    if (config->require_echo_cancelled && !config->capture.echo_cancelled) return ONESAY_ERR_AUDIO_CAPTURE;
    const onesay_rtc_audio_config_t copied = *config;
    const uint64_t initial_now = copied.now_unix_ms(copied.clock_context);
    if (!initial_now || !onesay_rtc_expiry_valid(session->admission.connection_material.expires_at))
        return ONESAY_ERR_INVALID_ARG;
    return join_publication(session, &copied, initial_now, true);
}

onesay_err_t onesay_esp32_rtc_read_audio_binding(const onesay_esp32_rtc_t *session,
    onesay_rtc_audio_binding_t *out) {
    if (!out) return ONESAY_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));
    if (!session || !session->publication.publication_id[0]) return ONESAY_ERR_INVALID_ARG;
    const onesay_rtc_publication_t *p = &session->publication;
    memcpy(out->publication_id, p->publication_id, sizeof(out->publication_id));
    memcpy(out->source_id, p->source_id, sizeof(out->source_id));
    memcpy(out->signal_id, p->signal_id, sizeof(out->signal_id));
    out->publication_generation = (uint64_t)p->publication_generation;
    memcpy(out->authority_expires_at, p->authority_expires_at, sizeof(out->authority_expires_at));
    return ONESAY_OK;
}

onesay_err_t onesay_esp32_rtc_read_media_status(const onesay_esp32_rtc_t *session,
    onesay_rtc_media_status_t *out) {
    if (!out) return ONESAY_ERR_INVALID_ARG;
    out->capture = ONESAY_OK; out->render = ONESAY_OK;
    if (!session || !session->capture || !session->renderer) return ONESAY_ERR_INVALID_ARG;
    out->capture = onesay_rtc_pcm_source_firmware_error(session->capture);
    out->render = onesay_rtc_pcm_render_firmware_error(session->renderer);
    return ONESAY_OK;
}
