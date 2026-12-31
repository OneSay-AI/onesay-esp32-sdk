#include "native.h"
#include "packet_owner.h"
#include "stream_owner.h"
#include "rpc_owner.h"
#include "../protocol/json.h"
#include "esp_opus_dec.h"
#include "esp_opus_enc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdlib.h>
#include <string.h>

static onesay_err_t native_error(livekit_err_t error) {
    switch (error) {
        case LIVEKIT_ERR_NONE: return ONESAY_OK;
        case LIVEKIT_ERR_NO_MEM: return ONESAY_ERR_NO_MEMORY;
        case LIVEKIT_ERR_INVALID_ARG:
        case LIVEKIT_ERR_INVALID_STATE: return ONESAY_ERR_INVALID_ARG;
        default: return ONESAY_ERR_PROTOCOL;
    }
}

/* LiveKit's participant info (client-sdk-esp32 livekit.c on_eng_participant_info: the join's local participant and later updates of
 * it, then the others, metadata included), for the owners that read it. The packet owner no longer
 * observes participants (no Control peer bindings to match). */
static void participant_info(const livekit_participant_info_t *info, void *opaque) {
    onesay_rtc_rpc_owner_agents(opaque, info);
}

static void native_state(livekit_connection_state_t state, void *opaque) {
    onesay_esp32_rtc_t *session = opaque;
    /* Before the closed latch, as close waits for this after it latches. */
    atomic_store(&session->native_live, state == LIVEKIT_CONNECTION_STATE_CONNECTING || state == LIVEKIT_CONNECTION_STATE_CONNECTED ||
        state == LIVEKIT_CONNECTION_STATE_RECONNECTING);
    if (state != LIVEKIT_CONNECTION_STATE_CONNECTING && state != LIVEKIT_CONNECTION_STATE_CONNECTED) onesay_rtc_rpc_owner_agents_forget(session);
    /* No application callback or borrowed native event escapes this call. Close
     * latches first; queued connected/reconnecting callbacks cannot reopen it. */
    if (atomic_load(&session->closed)) return;
    /* Why the engine ended, read in the state callback as LiveKit's own header example does. LiveKit reports
     * FAILED only for its disconnected state with a reason, after which it does not retry (a retry is RECONNECTING), so the reason is
     * kept for FAILED alone. */
    if (state == LIVEKIT_CONNECTION_STATE_FAILED)
        atomic_store(&session->failure_reason, (int)livekit_room_get_failure_reason(session->room));
    int projected;
    switch (state) {
        case LIVEKIT_CONNECTION_STATE_CONNECTING:
            projected = ONESAY_RTC_CONNECTING; break;
        case LIVEKIT_CONNECTION_STATE_CONNECTED:
            projected = ONESAY_RTC_CONNECTED; break;
        case LIVEKIT_CONNECTION_STATE_RECONNECTING:
            projected = ONESAY_RTC_RECONNECTING; break;
        case LIVEKIT_CONNECTION_STATE_DISCONNECTED:
        case LIVEKIT_CONNECTION_STATE_FAILED:
        default:
            projected = ONESAY_RTC_FAILED; break;
    }
    /* A close racing this callback must remain terminal even if its initial
     * closed load preceded the close. Native destroy still joins the callback
     * before storage is released. */
    int observed = atomic_load(&session->state);
    while (observed != ONESAY_RTC_CLOSED &&
        !atomic_compare_exchange_weak(&session->state, &observed, projected)) {}
}

/* LiveKit's system init registers no codec: its examples do it in their own media init. The adapter owns that init here, and
 * only Opus is registered, as the defaults would link every enabled codec. A later connect finds them registered. */
static onesay_err_t register_opus(void) {
    const esp_audio_err_t encoder = esp_opus_enc_register();
    const esp_audio_err_t decoder = esp_opus_dec_register();
    return (encoder == ESP_AUDIO_ERR_OK || encoder == ESP_AUDIO_ERR_ALREADY_EXIST) &&
        (decoder == ESP_AUDIO_ERR_OK || decoder == ESP_AUDIO_ERR_ALREADY_EXIST) ? ONESAY_OK : ONESAY_ERR_AUDIO_CAPTURE;
}

onesay_err_t onesay_esp32_rtc_read_failure(const onesay_esp32_rtc_t *session, onesay_rtc_failure_t *output) {
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    memset(output, 0, sizeof(*output));
    if (session == NULL) return ONESAY_ERR_INVALID_ARG;
    const livekit_failure_reason_t reason = (livekit_failure_reason_t)atomic_load(&session->failure_reason);
    if (reason == LIVEKIT_FAILURE_REASON_NONE) return ONESAY_OK;
    const char *name = livekit_failure_reason_str(reason);
    if (name != NULL) {
        strncpy(output->reason, name, sizeof(output->reason) - 1U);
    }
    /* Recorded only on LiveKit's FAILED state, so a recorded reason is one LiveKit will not retry. */
    output->final = true;
    return ONESAY_OK;
}

onesay_err_t onesay_rtc_native_connect(onesay_esp32_rtc_t *session,
    const onesay_rtc_native_audio_t *audio, uint64_t now_unix_ms) {
    if (session == NULL || audio == NULL || session->connect_attempted ||
        atomic_load(&session->closed) || session->room != NULL ||
        audio->capturer == NULL || audio->renderer == NULL ||
        audio->sample_rate != 16000U || audio->channel_count != 1U ||
        !session->publication_attempted ||
        !session->admission.capabilities.audio || now_unix_ms == 0U ||
        /* Presence and form only; livekit-server judges the token's time. */
        !onesay_rtc_expiry_valid(session->admission.connection_material.expires_at))
        return ONESAY_ERR_INVALID_ARG;

    session->connect_attempted = true;
    onesay_rtc_packet_owner_start(session);
    onesay_err_t result = native_error(livekit_system_init());
    if (result == ONESAY_OK) result = register_opus();
    if (result == ONESAY_OK) {
        /* Upstream livekit_room_options_t (client-sdk-esp32 v0.3.11 include/livekit.h, unmodified):
         * LiveKit publishes the microphone with CONFIG_LK_PUB_AUDIO_TRACK_NAME and source MICROPHONE. */
        const livekit_room_options_t options = {
            .publish = {
                .kind = LIVEKIT_MEDIA_TYPE_AUDIO,
                .audio_encode = {.codec = LIVEKIT_AUDIO_CODEC_OPUS,
                    .sample_rate = 16000U, .channel_count = 1U},
                .capturer = audio->capturer
            },
            .subscribe = {.kind = LIVEKIT_MEDIA_TYPE_AUDIO, .renderer = audio->renderer},
            .on_state_changed = native_state,
            .on_participant_info = participant_info,
            .ctx = session
        };
        result = native_error(livekit_room_create(&session->room, &options));
    }
    if (result == ONESAY_OK) result = onesay_rtc_stream_owner_install(session);
    if (result == ONESAY_OK) result = onesay_rtc_rpc_owner_install(session);
    if (result == ONESAY_OK) {
        atomic_store(&session->state, ONESAY_RTC_CONNECTING);
        result = native_error(livekit_room_connect(session->room,
            session->admission.connection_material.server_url,
            session->admission.connection_material.access_token));
    }
    /* Official engine_connect copies its URL/token into its own event. Our copy
     * is never retained for a second attempt. Native cleanup owns that event. */
    onesay_json_secure_zero(&session->admission.connection_material,
        sizeof(session->admission.connection_material));
    if (result != ONESAY_OK) atomic_store(&session->state, ONESAY_RTC_FAILED);
    return result;
}

onesay_err_t onesay_esp32_rtc_close(onesay_esp32_rtc_t **owner) {
    if (owner == NULL || *owner == NULL) return ONESAY_ERR_INVALID_ARG;
    onesay_esp32_rtc_t *session = *owner;
    if (onesay_rtc_stream_owner_busy(session) || onesay_rtc_rpc_owner_busy(session)) return ONESAY_ERR_INVALID_ARG;
    atomic_store(&session->closed, true);
    atomic_store(&session->state, ONESAY_RTC_CLOSED);
    onesay_rtc_packet_owner_close(session);
    onesay_rtc_stream_owner_disable(session);
    onesay_rtc_rpc_owner_disable(session);
    onesay_rtc_pcm_source_cancel(session->capture);
    onesay_rtc_pcm_render_cancel(session->renderer);
    /* Preserve content-free resource IDs for canonical cleanup after any local
     * failure. Native material is erased immediately. */
    onesay_json_secure_zero(&session->admission.connection_material,
        sizeof(session->admission.connection_material));
    if (session->room != NULL) {
        /* close is asynchronous; only destroy releases native ownership. Do not
         * free our callback context based on the close return or state event. */
        const onesay_err_t closed = native_error(livekit_room_close(session->room));
        if (closed != ONESAY_OK) return closed;
        /* Destroy straight after close can skip peer_disconnect, leaving the subscriber's thread
         * delivering into the renderer closed below. DISCONNECTED is notified after it ran. */
        for (uint32_t waited = 0U; atomic_load(&session->native_live) && waited < 5000U; waited += 10U) vTaskDelay(pdMS_TO_TICKS(10U));
        const onesay_err_t destroyed = native_error(livekit_room_destroy(session->room));
        if (destroyed != ONESAY_OK) return destroyed;
        session->room = NULL;
    }
    /* Native destroy has joined LiveKit's callbacks, so no new packet enters av_render. av_render's own ARender task can
     * still be inside a render write; av_render_close ends it. The render close answers ONESAY_ERR_INVALID_ARG only when a
     * write is in progress at the moment it checks, and then keeps its owner. A cleanup failure retains this owner and any
     * remaining media for retry. */
    const onesay_err_t capture_closed = onesay_rtc_pcm_source_close(&session->capture);
    const onesay_err_t render_closed = onesay_rtc_pcm_render_close(&session->renderer);
    if (capture_closed != ONESAY_OK) return capture_closed;
    if (render_closed != ONESAY_OK) return render_closed;
    onesay_rtc_stream_owner_destroy(session);
    onesay_rtc_rpc_owner_destroy(session);
    onesay_rtc_packet_owner_destroy(session);
    onesay_rtc_clear_publication(&session->publication);
    onesay_json_secure_zero(session, sizeof(*session));
    free(session);
    *owner = NULL;
    return ONESAY_OK;
}
