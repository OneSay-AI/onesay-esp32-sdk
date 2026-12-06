#include "voice_button.h"
#include "onesay_esp32_events.h"

#include <stdio.h>
#include <string.h>

static void erase(void *value, size_t length) {
    volatile unsigned char *bytes = value;
    while (length-- > 0U) *bytes++ = 0U;
}

void onesay_voice_button_clear_results(onesay_voice_button_t *example) {
    if (example == NULL) return;
    erase(&example->delta, sizeof(example->delta));
    erase(&example->final, sizeof(example->final));
}

/* Copy callback-borrowed results, never their pointers; no client reentrancy. */
static void receive_event(onesay_client_t *client, const onesay_event_t *event, void *opaque) {
    onesay_voice_button_t *example = opaque;
    (void)client;
    if (event->type == ONESAY_EVENT_ARTIFACT_DELTA || event->type == ONESAY_EVENT_ARTIFACT_FINALIZED) {
        onesay_voice_button_result_t *copy = event->type == ONESAY_EVENT_ARTIFACT_DELTA ?
            &example->delta : &example->final;
        erase(copy, sizeof(*copy));
        if (event->content_length > ONESAY_MAX_EVENT_CONTENT_BYTES) {
            example->error = ONESAY_ERR_BUFFER_OVERFLOW;
            return;
        }
        memcpy(copy->task_id, event->task_id, sizeof(copy->task_id));
        memcpy(copy->signal_stream_id, event->signal_stream_id, sizeof(copy->signal_stream_id));
        memcpy(copy->artifact_id, event->artifact_id, sizeof(copy->artifact_id));
        copy->revision = event->artifact_revision;
        copy->length = event->content_length;
        memcpy(copy->text, event->content, copy->length);
        copy->available = true;
    } else if (event->type == ONESAY_EVENT_TASK_COMPLETED) {
        example->completed = true;
    } else if (event->type == ONESAY_EVENT_TASK_CANCELLED) {
        example->cancelled = true;
    } else if (event->type == ONESAY_EVENT_ERROR || event->type == ONESAY_EVENT_TASK_FAILED ||
        event->type == ONESAY_EVENT_SIGNAL_FAILED || event->type == ONESAY_EVENT_CONNECTION_RESUME_REJECTED) {
        /* Server policy/error responses never imply automatic reconnect. */
        example->server_error = true;
        example->error = event->error == ONESAY_OK ? ONESAY_ERR_PROTOCOL : event->error;
    }
}

/* Signal admission reads the Device's capability report (audio input present, at most 300 s old), so the
 * example publishes it right before each connect. The secret comes from the example's own credential store
 * and is erased on every path; the SDK uses it only for a fresh short-token exchange. */
static onesay_err_t publish_capabilities(onesay_voice_button_t *example) {
    uint8_t secret[ONESAY_MAX_DEVICE_SECRET_BYTES];
    size_t length = 0U;
    onesay_err_t result = example->config.credentials.load(example->config.credentials.context, secret, sizeof(secret), &length);
    if (result == ONESAY_OK && (length == 0U || length > sizeof(secret))) result = ONESAY_ERR_AUTH;
    if (result == ONESAY_OK) result = onesay_esp32_control_publish_capabilities(&example->control, secret, length, true);
    erase(secret, sizeof(secret));
    return result;
}

onesay_err_t onesay_voice_button_init(onesay_voice_button_t *example,
    const onesay_voice_button_config_t *config) {
    if (example == NULL || config == NULL || example->active || config->read_audio == NULL ||
        config->wait == NULL || config->credentials.load == NULL || config->credentials.erase == NULL ||
        config->source_id == NULL || config->room_id == NULL || config->start_message_id == NULL ||
        config->join_message_id == NULL || config->task_message_id == NULL ||
        config->end_message_id == NULL || config->websocket.now == NULL) return ONESAY_ERR_INVALID_ARG;
    memset(example, 0, sizeof(*example));
    example->config = *config;
    example->active = true;
    onesay_err_t result = onesay_esp32_control_init(&example->control, &config->control);
    if (result == ONESAY_OK) result = onesay_esp32_control_set_binding(&example->control,
        config->source_id, config->room_id);
    if (result == ONESAY_OK) {
        onesay_esp32_websocket_config_t websocket = config->websocket;
        websocket.on_text_message = onesay_esp32_client_receive_text;
        websocket.text_message_context = &example->client;
        result = onesay_esp32_websocket_init(&example->websocket, &websocket);
    }
    if (result == ONESAY_OK) {
        const onesay_client_config_t client = {
            .environment = config->control.environment,
            .credential_store = config->credentials,
            .control_plane = onesay_esp32_control_plane(&example->control),
            .transport = onesay_esp32_websocket_transport(&example->websocket),
            .reconnect_wait = config->wait,
            .reconnect_wait_context = config->board_context,
            .event_handler = receive_event,
            .event_user_data = example,
        };
        result = onesay_client_init(&example->client, &client,
            example->replay, ONESAY_VOICE_BUTTON_REPLAY_SLOTS,
            example->events, ONESAY_VOICE_BUTTON_EVENT_SLOTS);
    }
    if (result != ONESAY_OK) {
        /* init never opens a connection, so no native transport is retained. */
        if (example->control.initialized) (void)onesay_esp32_control_deinit(&example->control);
        erase(example, sizeof(*example));
    }
    return result;
}

onesay_err_t onesay_voice_button_connect(onesay_voice_button_t *example) {
    if (example == NULL || !example->active || example->connect_attempted) return ONESAY_ERR_INVALID_ARG;
    example->connect_attempted = true;
    example->error = publish_capabilities(example);
    if (example->error == ONESAY_OK) example->error = onesay_client_connect(&example->client);
    return example->error;
}

onesay_err_t onesay_voice_button_step(onesay_voice_button_t *example) {
    if (example == NULL || !example->active || !example->connect_attempted) return ONESAY_ERR_INVALID_ARG;
    if (example->error != ONESAY_OK) return example->error;
    if (example->completed || example->cancelled) return ONESAY_OK;
    size_t processed = 0U;
    size_t dispatched = 0U;
    const onesay_err_t polled = onesay_esp32_websocket_poll(&example->websocket, 1U, &processed);
    const onesay_err_t delivered = onesay_client_dispatch(&example->client,
        ONESAY_VOICE_BUTTON_EVENT_SLOTS, &dispatched);
    /* A terminal network result may accompany a deliverable final/cancel event. */
    if (example->error != ONESAY_OK) return example->error;
    if (delivered != ONESAY_OK) return example->error = delivered;
    if (example->completed || example->cancelled) return ONESAY_OK;
    if (polled != ONESAY_OK) return example->error = polled;
    /* Return newly bound IDs before sending a dependent operation. The caller
     * can select this operation's delegation using the real participant ID. */
    if (processed > 0U) return ONESAY_OK;
    onesay_client_t *client = &example->client;
    if (client->state == ONESAY_CLIENT_READY && client->connection_welcomed &&
        !client->room_joined && !example->join_requested) {
        example->error = onesay_esp32_websocket_join_room(&example->websocket,
            example->config.display_name, example->config.display_name_length,
            example->config.join_message_id, example->config.join_message_id_length);
        if (example->error == ONESAY_OK) example->join_requested = true;
    } else if (client->state == ONESAY_CLIENT_READY && client->connection_welcomed &&
        client->room_joined && client->participant_active && !client->reconnecting) {
        example->error = onesay_client_start_dictation(client,
            example->config.start_message_id, example->config.start_message_id_length,
            example->config.delegation_id, example->config.delegation_id_length);
    } else if (client->state == ONESAY_CLIENT_RECORDING && !client->reconnecting &&
        !client->task_created && !example->task_requested) {
        onesay_esp32_dictation_task_input_t input = example->config.task_input;
        const size_t length = strlen(client->binding.signal_stream_id);
        if (length >= sizeof(input.signal_stream_id)) example->error = ONESAY_ERR_INVALID_ARG;
        else {
            erase(input.signal_stream_id, sizeof(input.signal_stream_id));
            memcpy(input.signal_stream_id, client->binding.signal_stream_id, length);
            example->error = onesay_esp32_websocket_create_dictation_task(&example->websocket,
                &input, example->config.task_message_id, example->config.task_message_id_length);
            if (example->error == ONESAY_OK) example->task_requested = true;
        }
        erase(&input, sizeof(input));
    } else if (client->state == ONESAY_CLIENT_RECORDING && client->task_created &&
        !client->reconnecting && !example->cancel_requested) {
        /* Backpressure before capture: only real ACKs release replay slots. */
        if (!example->input_finished && client->replay.count < client->replay.capacity) {
            uint32_t samples = 0U;
            bool finished = false;
            example->error = example->config.read_audio(example->config.board_context,
                example->pcm, ONESAY_MAX_AUDIO_FRAME_SAMPLES, &samples, &finished);
            if (example->error == ONESAY_OK && samples > ONESAY_MAX_AUDIO_FRAME_SAMPLES)
                example->error = ONESAY_ERR_AUDIO_FORMAT;
            if (example->error == ONESAY_OK) {
                example->input_finished = finished;
                if (samples > 0U) example->error = onesay_client_write_audio(client, example->pcm, samples);
            }
            /* A send error may follow admission. SDK recovery uses the retained
             * frame; never capture/enqueue that same input again as a new frame. */
            erase(example->pcm, sizeof(example->pcm));
        }
        if (example->error == ONESAY_OK && example->input_finished && client->replay.count == 0U)
            example->error = onesay_client_end_signal(client,
                example->config.end_message_id, example->config.end_message_id_length);
    }
    return example->error;
}

onesay_err_t onesay_voice_button_cancel(onesay_voice_button_t *example,
    const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length) {
    if (example == NULL || !example->active || example->error != ONESAY_OK ||
        example->completed || example->cancelled || example->cancel_requested ||
        !example->client.task_created) return ONESAY_ERR_INVALID_ARG;
    onesay_action_task_cancel_input_t input = {0};
    const size_t length = strlen(example->client.binding.task_id);
    if (length >= sizeof(input.task_id)) return ONESAY_ERR_INVALID_ARG;
    memcpy(input.task_id, example->client.binding.task_id, length);
    const onesay_err_t result = onesay_esp32_websocket_cancel_task(&example->websocket,
        &input, message_id, message_id_length, delegation_id, delegation_id_length);
    erase(&input, sizeof(input));
    if (result == ONESAY_OK) example->cancel_requested = true;
    else example->error = result;
    return result;
}

onesay_err_t onesay_voice_button_reconnect(onesay_voice_button_t *example, uint32_t jitter_seed) {
    if (example == NULL || !example->active || example->server_error || example->completed ||
        example->cancelled || example->error == ONESAY_OK ||
        !onesay_reconnect_allowed(example->error, 0U)) return ONESAY_ERR_INVALID_ARG;
    /* The report lives 300 s; a reconnect publishes it again. A failed publish is the reconnect's result and no reconnect
     * is attempted, as for the first connect. */
    const onesay_err_t published = publish_capabilities(example);
    example->error = published == ONESAY_OK ? onesay_client_reconnect(&example->client, example->error, jitter_seed) : published;
    return example->error;
}

onesay_err_t onesay_voice_button_close(onesay_voice_button_t *example) {
    if (example == NULL || !example->active) return ONESAY_ERR_INVALID_ARG;
    if (example->websocket.client_handle != NULL) {
        onesay_err_t result;
        if (example->client.initialized && example->client.state != ONESAY_CLIENT_DISCONNECTED)
            result = onesay_client_disconnect(&example->client);
        else {
            const onesay_transport_t transport = onesay_esp32_websocket_transport(&example->websocket);
            result = transport.close(transport.context);
        }
        if (result != ONESAY_OK) return result; /* Ownership stays with this caller. */
    }
    const onesay_err_t result = onesay_esp32_control_deinit(&example->control);
    if (result != ONESAY_OK) return result;
    onesay_client_deinit(&example->client);
    erase(example, sizeof(*example));
    return ONESAY_OK;
}

/* firmware supplies secure storage, trust/UTC, connected network, IDs and PCM.
 * Control HTTP and Task WSS always use the real public SDK adapters above. */
__attribute__((weak)) onesay_err_t onesay_voice_button_configure(onesay_voice_button_config_t *config) {
    (void)config;
    return ONESAY_ERR_AUTH;
}

/* Static storage survives a failed close when this bounded demo returns. */
static onesay_voice_button_t app_state;

onesay_err_t onesay_voice_button_retry_app_close(void) {
    return app_state.active ? onesay_voice_button_close(&app_state) : ONESAY_OK;
}

void app_main(void) {
    onesay_voice_button_t *const example = &app_state;
    static onesay_voice_button_config_t config;
    if (example->active) {
        printf("OneSay task example cleanup is still required\n");
        return;
    }
    onesay_err_t result = onesay_voice_button_configure(&config);
    if (result == ONESAY_OK) result = onesay_voice_button_init(example, &config);
    if (result == ONESAY_OK) result = onesay_voice_button_connect(example);
    for (size_t step = 0U; result == ONESAY_OK && step < 6000U &&
        !example->completed && !example->cancelled; step++) {
        result = onesay_voice_button_step(example);
        if (result == ONESAY_OK && !example->completed && !example->cancelled)
            result = config.wait(config.board_context, 10U);
    }
    if (example->active) {
        if (result == ONESAY_OK && !example->completed && !example->cancelled) result = ONESAY_ERR_WIFI_UNAVAILABLE;
        if (config.consume_result != NULL && (example->delta.available || example->final.available))
            config.consume_result(config.board_context, &example->delta, &example->final);
        onesay_err_t closed = onesay_voice_button_close(example);
        for (size_t retry = 0U; closed != ONESAY_OK && retry < 2U; retry++) {
            if (config.wait(config.board_context, 100U) != ONESAY_OK) break;
            closed = onesay_voice_button_close(example);
        }
        if (closed != ONESAY_OK) result = closed;
    }
    /* Never print credentials, tickets, connection material or transcript text. */
    printf("OneSay task example status=%d retained=%d\n", (int)result, example->active ? 1 : 0);
}
