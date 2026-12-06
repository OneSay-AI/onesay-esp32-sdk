#include "onesay_client.h"
#include "onesay_delegation_contract.h"
#include "../protocol/message_id.h"

#include <string.h>

static void secure_zero(void *value, size_t length) {
    volatile uint8_t *bytes = (volatile uint8_t *)value;
    while (length > 0U) {
        *bytes++ = 0U;
        length--;
    }
}

static bool is_ulid_character(char value) {
    return (value >= '0' && value <= '9') ||
        (value >= 'A' && value <= 'H') ||
        (value >= 'J' && value <= 'N') ||
        (value >= 'P' && value <= 'T') ||
        (value >= 'V' && value <= 'Z');
}

static size_t bounded_string_length(const char *value, size_t capacity) {
    size_t length;
    if (value == NULL) return capacity;
    for (length = 0U; length < capacity; length++) {
        if (value[length] == '\0') return length;
    }
    return capacity;
}

static bool valid_resource_id(const char *value, const char *prefix) {
    size_t index;
    const size_t prefix_length = strlen(prefix);
    const size_t value_length = bounded_string_length(value, ONESAY_MAX_RESOURCE_ID_BYTES);
    if (value == NULL || strncmp(value, prefix, prefix_length) != 0) return false;
    if (value_length != prefix_length + 26U) return false;
    if (value[prefix_length] < '0' || value[prefix_length] > '7') return false;
    for (index = prefix_length; index < prefix_length + 26U; index++) {
        if (!is_ulid_character(value[index])) return false;
    }
    return true;
}

static bool valid_bootstrap_binding(const onesay_dictation_binding_t *binding) {
    return binding != NULL && binding->stream_handle == 0U &&
        valid_resource_id(binding->source_id, "src_") &&
        valid_resource_id(binding->room_id, "room_") &&
        binding->participant_id[0] == '\0' && binding->publication_id[0] == '\0' &&
        binding->signal_stream_id[0] == '\0' && binding->task_id[0] == '\0' && binding->artifact_id[0] == '\0';
}

static bool same_resource_id(const char *actual, const char *expected) {
    const size_t actual_length = bounded_string_length(actual, ONESAY_MAX_RESOURCE_ID_BYTES);
    const size_t expected_length = bounded_string_length(expected, ONESAY_MAX_RESOURCE_ID_BYTES);
    return actual_length < ONESAY_MAX_RESOURCE_ID_BYTES &&
        actual_length == expected_length &&
        memcmp(actual, expected, actual_length + 1U) == 0;
}

static bool event_matches_binding(const onesay_client_t *client, const onesay_event_t *event) {
    switch (event->type) {
        case ONESAY_EVENT_CONNECTION_WELCOME:
            return same_resource_id(event->room_id, client->binding.room_id);
        case ONESAY_EVENT_CONNECTION_RESUMED:
            return same_resource_id(event->participant_id, client->binding.participant_id) &&
                (!event->has_signal_checkpoint ||
                    (same_resource_id(event->signal_stream_id, client->binding.signal_stream_id) &&
                        event->stream_handle == client->binding.stream_handle)) &&
                (!event->has_task_checkpoint || same_resource_id(event->task_id, client->binding.task_id));
        case ONESAY_EVENT_CONNECTION_RESUME_REJECTED:
        case ONESAY_EVENT_CONNECTION_CLOSING:
        case ONESAY_EVENT_PONG:
            return true;
        case ONESAY_EVENT_ROOM_JOINED:
            return same_resource_id(event->room_id, client->binding.room_id) &&
                client->binding.participant_id[0] == '\0' && valid_resource_id(event->participant_id, "part_");
        case ONESAY_EVENT_ROOM_LEFT:
            return same_resource_id(event->room_id, client->binding.room_id);
        case ONESAY_EVENT_PARTICIPANT_JOINED:
        case ONESAY_EVENT_PARTICIPANT_LEFT:
            return same_resource_id(event->room_id, client->binding.room_id) &&
                same_resource_id(event->participant_id, client->binding.participant_id);
        case ONESAY_EVENT_SIGNAL_OPENED:
            return client->binding.signal_stream_id[0] == '\0' && client->binding.publication_id[0] == '\0' &&
                client->binding.stream_handle == 0U && valid_resource_id(event->signal_stream_id, "sig_") &&
                valid_resource_id(event->publication_id, "pub_") && event->stream_handle != 0U;
        case ONESAY_EVENT_AUDIO_ACK:
            return same_resource_id(event->signal_stream_id, client->binding.signal_stream_id) &&
                event->stream_handle == client->binding.stream_handle;
        case ONESAY_EVENT_SIGNAL_ENDED:
        case ONESAY_EVENT_SIGNAL_FAILED:
            return same_resource_id(event->signal_stream_id, client->binding.signal_stream_id);
        case ONESAY_EVENT_TASK_CREATED:
            return client->binding.task_id[0] == '\0' && valid_resource_id(event->task_id, "task_") &&
                same_resource_id(event->signal_stream_id, client->binding.signal_stream_id);
        case ONESAY_EVENT_TASK_STARTED:
        case ONESAY_EVENT_TASK_FAILED:
        case ONESAY_EVENT_TASK_CANCELLED:
            return same_resource_id(event->task_id, client->binding.task_id);
        case ONESAY_EVENT_ARTIFACT_DELTA:
        case ONESAY_EVENT_ARTIFACT_FINALIZED:
            return same_resource_id(event->task_id, client->binding.task_id) &&
                same_resource_id(event->signal_stream_id, client->binding.signal_stream_id) &&
                valid_resource_id(event->artifact_id, "art_") &&
                (client->binding.artifact_id[0] == '\0' || same_resource_id(event->artifact_id, client->binding.artifact_id));
        case ONESAY_EVENT_TASK_COMPLETED:
            return same_resource_id(event->task_id, client->binding.task_id) &&
                same_resource_id(event->artifact_id, client->binding.artifact_id);
        case ONESAY_EVENT_ERROR:
            return true;
        default:
            return false;
    }
}

static bool valid_config(const onesay_client_config_t *config) {
    return config != NULL &&
        (config->environment == ONESAY_ENVIRONMENT_PRODUCTION || (config->environment == ONESAY_ENVIRONMENT_CUSTOM && onesay_custom_endpoints_set())) &&
        config->credential_store.load != NULL &&
        config->credential_store.erase != NULL &&
        config->control_plane.exchange_and_prepare != NULL &&
        config->control_plane.exchange_resume != NULL &&
        config->transport.connect != NULL &&
        config->transport.signal_open != NULL &&
        config->transport.send_binary != NULL &&
        config->transport.signal_end != NULL &&
        config->transport.close != NULL &&
        config->reconnect_wait != NULL &&
        config->event_handler != NULL;
}

static const char *realtime_url(onesay_environment_t environment) {
    return environment == ONESAY_ENVIRONMENT_CUSTOM
        ? ONESAY_PLATFORM_REALTIME_CUSTOM
        : ONESAY_PLATFORM_REALTIME_PRODUCTION;
}

static onesay_err_t enqueue_event(onesay_client_t *client, const onesay_event_t *event) {
    onesay_event_t *slot;
    if (event->content_length > ONESAY_MAX_EVENT_CONTENT_BYTES) return ONESAY_ERR_INVALID_ARG;
    if (client->event_count == client->event_capacity) return ONESAY_ERR_BUFFER_OVERFLOW;
    slot = &client->event_slots[(client->event_head + client->event_count) % client->event_capacity];
    *slot = *event;
    secure_zero(slot->resume_token, sizeof(slot->resume_token));
    slot->resume_token_length = 0U;
    slot->content[event->content_length] = '\0';
    client->event_count++;
    return ONESAY_OK;
}

static void fail_client(onesay_client_t *client) {
    client->state = ONESAY_CLIENT_FAILED;
}

static void reset_session(onesay_client_t *client) {
    size_t index;
    for (index = 0U; index < client->replay.capacity; index++) secure_zero(&client->replay.slots[index], sizeof(client->replay.slots[index]));
    for (index = 0U; index < client->event_capacity; index++) secure_zero(&client->event_slots[index], sizeof(client->event_slots[index]));
    client->replay.head = 0U;
    client->replay.count = 0U;
    client->replay.has_last_sequence = false;
    client->replay.last_sequence = 0U;
    client->event_head = 0U;
    client->event_count = 0U;
    client->next_sequence = 0U;
    client->next_sample_start = 0U;
    client->last_ack_sequence = 0U;
    client->last_ack_sample = 0U;
    client->last_event_sequence = 0U;
    client->last_artifact_revision = 0U;
    client->audio_buffer_high_water_samples = 0U;
    client->reconnect_count = 0U;
    client->has_event_sequence = false;
    client->has_ack_checkpoint = false;
    client->connection_welcomed = false;
    client->room_joined = false;
    client->participant_active = false;
    client->task_created = false;
    client->artifact_finalized = false;
    client->task_completed = false;
    client->reconnecting = false;
    secure_zero(client->resume_token, sizeof(client->resume_token));
    client->resume_token_length = 0U;
    memset(&client->binding, 0, sizeof(client->binding));
}

static uint32_t read_be32(const uint8_t *value) {
    return ((uint32_t)value[0] << 24U) |
        ((uint32_t)value[1] << 16U) |
        ((uint32_t)value[2] << 8U) |
        (uint32_t)value[3];
}

static uint64_t read_be64(const uint8_t *value) {
    return ((uint64_t)read_be32(value) << 32U) | read_be32(value + 4U);
}

static bool known_ack_sample(const onesay_client_t *client, uint32_t sequence, uint64_t *sample) {
    size_t index;
    const onesay_replay_slot_t *slot;
    uint64_t sample_start;
    uint32_t sample_count;
    if (client->has_ack_checkpoint && sequence == client->last_ack_sequence) {
        *sample = client->last_ack_sample;
        return true;
    }
    for (index = 0U; index < client->replay.count; index++) {
        slot = onesay_replay_at(&client->replay, index);
        if (slot == NULL || slot->length < ONESAY_BINARY_AUDIO_HEADER_BYTES) return false;
        if (slot->sequence != sequence) continue;
        sample_start = read_be64(slot->bytes + 16U);
        sample_count = read_be32(slot->bytes + 24U);
        if (UINT64_MAX - sample_start < sample_count) return false;
        *sample = sample_start + sample_count;
        return true;
    }
    return false;
}

static onesay_err_t apply_resume_checkpoint(onesay_client_t *client, const onesay_event_t *event) {
    uint64_t expected_sample = 0U;
    onesay_client_state_t next_state = client->state;
    onesay_err_t result;
    bool replay_allowed = true;
    if (!client->reconnecting || !client->room_joined || !client->participant_active) return ONESAY_ERR_PROTOCOL;
    if ((client->state == ONESAY_CLIENT_RECORDING || client->state == ONESAY_CLIENT_FINALIZING ||
            client->state == ONESAY_CLIENT_COMPLETED) && !event->has_signal_checkpoint) return ONESAY_ERR_PROTOCOL;
    if (client->task_created && !event->has_task_checkpoint) return ONESAY_ERR_PROTOCOL;
    if (event->has_task_checkpoint && event->task_checkpoint == ONESAY_TASK_CHECKPOINT_NONE) return ONESAY_ERR_PROTOCOL;
    if (event->has_task_checkpoint) {
        switch (event->task_checkpoint) {
            case ONESAY_TASK_CHECKPOINT_WAITING_INPUT:
            case ONESAY_TASK_CHECKPOINT_RUNNING:
                if (client->state != ONESAY_CLIENT_RECORDING) return ONESAY_ERR_PROTOCOL;
                break;
            case ONESAY_TASK_CHECKPOINT_FINALIZING:
            case ONESAY_TASK_CHECKPOINT_COMPLETED:
                if (client->state != ONESAY_CLIENT_RECORDING && client->state != ONESAY_CLIENT_FINALIZING &&
                    client->state != ONESAY_CLIENT_COMPLETED) return ONESAY_ERR_PROTOCOL;
                if (client->state != ONESAY_CLIENT_COMPLETED) next_state = ONESAY_CLIENT_FINALIZING;
                replay_allowed = false;
                break;
            case ONESAY_TASK_CHECKPOINT_FAILED:
            case ONESAY_TASK_CHECKPOINT_CANCELLED:
            case ONESAY_TASK_CHECKPOINT_EXPIRED:
                client->reconnecting = false;
                fail_client(client);
                return ONESAY_ERR_PROVIDER;
            default:
                return ONESAY_ERR_PROTOCOL;
        }
    }
    if (event->has_signal_checkpoint && event->ack_available) {
        if (client->has_ack_checkpoint && event->contiguous_sequence < client->last_ack_sequence) return ONESAY_ERR_PROTOCOL;
        if (!known_ack_sample(client, event->contiguous_sequence, &expected_sample) ||
            expected_sample != event->contiguous_sample) return ONESAY_ERR_PROTOCOL;
        result = onesay_replay_ack(&client->replay, event->contiguous_sequence);
        if (result != ONESAY_OK) return ONESAY_ERR_PROTOCOL;
        client->has_ack_checkpoint = true;
        client->last_ack_sequence = event->contiguous_sequence;
        client->last_ack_sample = event->contiguous_sample;
    }
    client->state = next_state;
    client->reconnecting = false;
    client->connection_welcomed = true;
    if (replay_allowed && client->replay.count > 0U &&
        (client->state == ONESAY_CLIENT_RECORDING || client->state == ONESAY_CLIENT_FINALIZING)) {
        result = onesay_client_replay_unacked(client);
        if (result != ONESAY_OK) {
            client->reconnecting = false;
            client->connection_welcomed = false;
            return result;
        }
    }
    if (client->reconnect_count < UINT32_MAX) client->reconnect_count++;
    return ONESAY_OK;
}

onesay_err_t onesay_client_init(
    onesay_client_t *client,
    const onesay_client_config_t *config,
    onesay_replay_slot_t *replay_slots,
    size_t replay_capacity,
    onesay_event_t *event_slots,
    size_t event_capacity
) {
    onesay_err_t result;
    if (client == NULL || !valid_config(config) || replay_slots == NULL || replay_capacity == 0U || replay_capacity > ONESAY_MAX_REPLAY_SLOTS || event_slots == NULL || event_capacity == 0U || event_capacity > ONESAY_MAX_EVENT_SLOTS) return ONESAY_ERR_INVALID_ARG;
    memset(client, 0, sizeof(*client));
    memset(event_slots, 0, event_capacity * sizeof(*event_slots));
    client->config = *config;
    client->state = ONESAY_CLIENT_DISCONNECTED;
    client->event_slots = event_slots;
    client->event_capacity = event_capacity;
    result = onesay_replay_init(&client->replay, replay_slots, replay_capacity);
    if (result != ONESAY_OK) return result;
    client->initialized = true;
    return ONESAY_OK;
}

onesay_err_t onesay_client_connect(onesay_client_t *client) {
    uint8_t secret[ONESAY_MAX_DEVICE_SECRET_BYTES];
    char ticket[ONESAY_MAX_TICKET_BYTES];
    size_t secret_length = 0U;
    size_t ticket_length = 0U;
    onesay_err_t result;
    if (client == NULL || !client->initialized || client->dispatching || client->state != ONESAY_CLIENT_DISCONNECTED) return ONESAY_ERR_INVALID_ARG;
    memset(secret, 0, sizeof(secret));
    memset(ticket, 0, sizeof(ticket));
    reset_session(client);
    result = client->config.credential_store.load(client->config.credential_store.context, secret, sizeof(secret), &secret_length);
    if (result != ONESAY_OK || secret_length == 0U || secret_length > sizeof(secret)) {
        secure_zero(secret, sizeof(secret));
        fail_client(client);
        return result == ONESAY_OK ? ONESAY_ERR_AUTH : result;
    }
    result = client->config.control_plane.exchange_and_prepare(
        client->config.control_plane.context,
        client->config.environment,
        secret,
        secret_length,
        &client->binding,
        ticket,
        sizeof(ticket),
        &ticket_length
    );
    secure_zero(secret, sizeof(secret));
    if (result != ONESAY_OK || !valid_bootstrap_binding(&client->binding) || ticket_length == 0U || ticket_length >= sizeof(ticket)) {
        secure_zero(ticket, sizeof(ticket));
        memset(&client->binding, 0, sizeof(client->binding));
        fail_client(client);
        return result == ONESAY_OK ? ONESAY_ERR_PROTOCOL : result;
    }
    ticket[ticket_length] = '\0';
    result = client->config.transport.connect(
        client->config.transport.context,
        realtime_url(client->config.environment),
        ONESAY_ESP32_REALTIME_SUBPROTOCOL,
        ticket,
        ticket_length
    );
    secure_zero(ticket, sizeof(ticket));
    if (result != ONESAY_OK) {
        memset(&client->binding, 0, sizeof(client->binding));
        fail_client(client);
        return result;
    }
    client->state = ONESAY_CLIENT_READY;
    return ONESAY_OK;
}

onesay_err_t onesay_client_reconnect(onesay_client_t *client, onesay_err_t reason, uint32_t jitter_seed) {
    uint8_t secret[ONESAY_MAX_DEVICE_SECRET_BYTES];
    char ticket[ONESAY_MAX_TICKET_BYTES];
    size_t secret_length;
    size_t ticket_length;
    uint32_t attempt;
    onesay_err_t result = reason;
    if (client == NULL || !client->initialized || client->dispatching || client->reconnecting ||
        client->state == ONESAY_CLIENT_DISCONNECTED || client->state == ONESAY_CLIENT_FAILED ||
        client->resume_token_length == 0U || client->resume_token_length >= sizeof(client->resume_token)) {
        return ONESAY_ERR_INVALID_ARG;
    }
    for (attempt = 0U; onesay_reconnect_allowed(result, attempt); attempt++) {
        result = client->config.reconnect_wait(
            client->config.reconnect_wait_context,
            onesay_reconnect_delay_ms(attempt, jitter_seed + attempt)
        );
        if (result != ONESAY_OK) break;
        secret_length = 0U;
        ticket_length = 0U;
        memset(secret, 0, sizeof(secret));
        memset(ticket, 0, sizeof(ticket));
        result = client->config.credential_store.load(
            client->config.credential_store.context,
            secret,
            sizeof(secret),
            &secret_length
        );
        if (result != ONESAY_OK || secret_length == 0U || secret_length > sizeof(secret)) {
            secure_zero(secret, sizeof(secret));
            result = result == ONESAY_OK ? ONESAY_ERR_AUTH : result;
            break;
        }
        result = client->config.control_plane.exchange_resume(
            client->config.control_plane.context,
            client->config.environment,
            secret,
            secret_length,
            &client->binding,
            client->resume_token,
            client->resume_token_length,
            ticket,
            sizeof(ticket),
            &ticket_length
        );
        secure_zero(secret, sizeof(secret));
        if (result == ONESAY_OK && (ticket_length == 0U || ticket_length >= sizeof(ticket))) result = ONESAY_ERR_PROTOCOL;
        if (result == ONESAY_OK) {
            ticket[ticket_length] = '\0';
            client->has_event_sequence = false;
            client->last_event_sequence = 0U;
            client->reconnecting = true;
            result = client->config.transport.connect(
                client->config.transport.context,
                realtime_url(client->config.environment),
                ONESAY_ESP32_REALTIME_SUBPROTOCOL,
                ticket,
                ticket_length
            );
            if (result == ONESAY_OK) {
                secure_zero(ticket, sizeof(ticket));
                return ONESAY_OK;
            }
            client->reconnecting = false;
        }
        secure_zero(ticket, sizeof(ticket));
    }
    secure_zero(secret, sizeof(secret));
    secure_zero(ticket, sizeof(ticket));
    fail_client(client);
    return result;
}

onesay_err_t onesay_client_start_dictation(onesay_client_t *client,
    const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length) {
    onesay_err_t result;
    onesay_delegation_selector_t selector;
    char original_id[129];
    if (!onesay_valid_message_id(message_id, message_id_length)) return ONESAY_ERR_INVALID_ARG;
    if (client == NULL || !client->initialized || client->dispatching || client->state != ONESAY_CLIENT_READY ||
        !client->connection_welcomed || !client->room_joined || !client->participant_active) return ONESAY_ERR_INVALID_ARG;
    if (!onesay_delegation_prepare_execution_selection("realtime", 8U, "signal.open", 11U,
        delegation_id, delegation_id_length, &selector, sizeof(selector))) return ONESAY_ERR_INVALID_ARG;
    memcpy(original_id, message_id, message_id_length);
    original_id[message_id_length] = '\0';
    result = client->config.transport.signal_open(client->config.transport.context, &client->binding,
        original_id, message_id_length,
        selector.delegation_id[0] == '\0' ? NULL : selector.delegation_id, strlen(selector.delegation_id));
    secure_zero(&selector, sizeof(selector));
    if (result != ONESAY_OK) return result;
    client->state = ONESAY_CLIENT_SIGNAL_OPENING;
    return ONESAY_OK;
}

onesay_err_t onesay_client_write_audio(
    onesay_client_t *client,
    const int16_t *pcm_s16le,
    uint32_t sample_count
) {
    uint8_t frame[ONESAY_MAX_FRAME_BYTES];
    uint64_t acknowledged_sample;
    uint64_t unacknowledged_samples;
    size_t frame_length = 0U;
    onesay_err_t result;
    if (client == NULL || !client->initialized || client->dispatching || client->state != ONESAY_CLIENT_RECORDING || pcm_s16le == NULL) return ONESAY_ERR_INVALID_ARG;
    if (client->next_sequence == UINT32_MAX || UINT64_MAX - client->next_sample_start < sample_count) {
        fail_client(client);
        return ONESAY_ERR_PROTOCOL;
    }
    result = onesay_encode_audio_frame(
        frame,
        sizeof(frame),
        client->binding.stream_handle,
        client->next_sequence,
        client->next_sample_start,
        0U,
        (const uint8_t *)pcm_s16le,
        sample_count,
        &frame_length
    );
    if (result != ONESAY_OK) return result;
    result = onesay_replay_push(&client->replay, client->next_sequence, frame, frame_length);
    if (result != ONESAY_OK) {
        if (result == ONESAY_ERR_BUFFER_OVERFLOW) fail_client(client);
        secure_zero(frame, sizeof(frame));
        return result;
    }
    client->next_sequence++;
    client->next_sample_start += sample_count;
    acknowledged_sample = client->has_ack_checkpoint ? client->last_ack_sample : 0U;
    if (acknowledged_sample > client->next_sample_start) {
        fail_client(client);
        secure_zero(frame, sizeof(frame));
        return ONESAY_ERR_PROTOCOL;
    }
    unacknowledged_samples = client->next_sample_start - acknowledged_sample;
    if (unacknowledged_samples > client->audio_buffer_high_water_samples) {
        client->audio_buffer_high_water_samples = unacknowledged_samples;
    }
    result = client->config.transport.send_binary(client->config.transport.context, frame, frame_length);
    secure_zero(frame, sizeof(frame));
    return result;
}

onesay_err_t onesay_client_replay_unacked(onesay_client_t *client) {
    size_t index;
    onesay_err_t result;
    const onesay_replay_slot_t *slot;
    if (client == NULL || !client->initialized || client->dispatching ||
        client->state != ONESAY_CLIENT_RECORDING) return ONESAY_ERR_INVALID_ARG;
    for (index = 0U; index < client->replay.count; index++) {
        slot = onesay_replay_at(&client->replay, index);
        if (slot == NULL) return ONESAY_ERR_PROTOCOL;
        result = client->config.transport.send_binary(client->config.transport.context, slot->bytes, slot->length);
        if (result != ONESAY_OK) return result;
    }
    return ONESAY_OK;
}

onesay_err_t onesay_client_end_signal(onesay_client_t *client,
    const char *message_id, size_t message_id_length) {
    onesay_err_t result;
    char original_id[129];
    if (!onesay_valid_message_id(message_id, message_id_length)) return ONESAY_ERR_INVALID_ARG;
    if (client == NULL || !client->initialized || client->dispatching || client->state != ONESAY_CLIENT_RECORDING || client->replay.count != 0U) return ONESAY_ERR_INVALID_ARG;
    memcpy(original_id, message_id, message_id_length);
    original_id[message_id_length] = '\0';
    result = client->config.transport.signal_end(client->config.transport.context, &client->binding, original_id, message_id_length);
    if (result != ONESAY_OK) return result;
    client->state = ONESAY_CLIENT_FINALIZING;
    return ONESAY_OK;
}

onesay_err_t onesay_client_accept_event(onesay_client_t *client, const onesay_event_t *event) {
    onesay_err_t result;
    uint64_t expected_ack_sample = 0U;
    bool deliver = true;
    if (client == NULL || event == NULL || !client->initialized || client->dispatching) return ONESAY_ERR_INVALID_ARG;
    if (event->event_sequence == 0U ||
        (client->has_event_sequence &&
            (client->last_event_sequence == UINT64_MAX || event->event_sequence != client->last_event_sequence + 1U))) {
        return ONESAY_ERR_PROTOCOL;
    }
    if (!event_matches_binding(client, event)) return ONESAY_ERR_PROTOCOL;
    switch (event->type) {
        case ONESAY_EVENT_CONNECTION_WELCOME:
            if (client->state != ONESAY_CLIENT_READY || client->connection_welcomed || client->room_joined) return ONESAY_ERR_PROTOCOL;
            client->connection_welcomed = true;
            break;
        case ONESAY_EVENT_CONNECTION_RESUMED:
            result = apply_resume_checkpoint(client, event);
            if (result != ONESAY_OK) return result;
            break;
        case ONESAY_EVENT_CONNECTION_RESUME_REJECTED:
            if (!client->reconnecting || client->state == ONESAY_CLIENT_DISCONNECTED ||
                client->state == ONESAY_CLIENT_FAILED || event->error != ONESAY_ERR_RESUME_REJECTED) return ONESAY_ERR_PROTOCOL;
            client->reconnecting = false;
            fail_client(client);
            break;
        case ONESAY_EVENT_CONNECTION_CLOSING:
            if (client->state == ONESAY_CLIENT_DISCONNECTED) return ONESAY_ERR_PROTOCOL;
            client->state = ONESAY_CLIENT_DISCONNECTED;
            client->room_joined = false;
            client->participant_active = false;
            break;
        case ONESAY_EVENT_ROOM_JOINED:
            if (client->state != ONESAY_CLIENT_READY || !client->connection_welcomed || client->room_joined ||
                event->resume_token_length == 0U || event->resume_token_length >= sizeof(client->resume_token)) return ONESAY_ERR_PROTOCOL;
            memcpy(client->binding.participant_id, event->participant_id, sizeof(client->binding.participant_id));
            secure_zero(client->resume_token, sizeof(client->resume_token));
            memcpy(client->resume_token, event->resume_token, event->resume_token_length);
            client->resume_token_length = event->resume_token_length;
            client->room_joined = true;
            client->participant_active = true;
            break;
        case ONESAY_EVENT_PARTICIPANT_JOINED:
            if (client->state != ONESAY_CLIENT_READY || !client->room_joined || !client->participant_active) return ONESAY_ERR_PROTOCOL;
            break;
        case ONESAY_EVENT_PARTICIPANT_LEFT:
            if (!client->room_joined || !client->participant_active) return ONESAY_ERR_PROTOCOL;
            client->participant_active = false;
            if (client->state != ONESAY_CLIENT_READY && client->state != ONESAY_CLIENT_COMPLETED) fail_client(client);
            break;
        case ONESAY_EVENT_ROOM_LEFT:
            if (!client->room_joined) return ONESAY_ERR_PROTOCOL;
            client->room_joined = false;
            client->participant_active = false;
            if (client->state == ONESAY_CLIENT_COMPLETED) client->state = ONESAY_CLIENT_READY;
            else if (client->state != ONESAY_CLIENT_READY) fail_client(client);
            break;
        case ONESAY_EVENT_SIGNAL_OPENED:
            if (client->state != ONESAY_CLIENT_SIGNAL_OPENING) return ONESAY_ERR_PROTOCOL;
            memcpy(client->binding.publication_id, event->publication_id, sizeof(client->binding.publication_id));
            memcpy(client->binding.signal_stream_id, event->signal_stream_id, sizeof(client->binding.signal_stream_id));
            client->binding.stream_handle = event->stream_handle;
            client->state = ONESAY_CLIENT_RECORDING;
            break;
        case ONESAY_EVENT_AUDIO_ACK:
            if (client->state != ONESAY_CLIENT_RECORDING && client->state != ONESAY_CLIENT_FINALIZING) return ONESAY_ERR_PROTOCOL;
            if (client->has_ack_checkpoint && event->contiguous_sequence < client->last_ack_sequence) return ONESAY_ERR_PROTOCOL;
            if (!known_ack_sample(client, event->contiguous_sequence, &expected_ack_sample) ||
                event->contiguous_sample != expected_ack_sample) return ONESAY_ERR_PROTOCOL;
            result = onesay_replay_ack(&client->replay, event->contiguous_sequence);
            if (result != ONESAY_OK) return result;
            client->has_ack_checkpoint = true;
            client->last_ack_sequence = event->contiguous_sequence;
            client->last_ack_sample = event->contiguous_sample;
            break;
        case ONESAY_EVENT_TASK_CREATED:
            if (client->state != ONESAY_CLIENT_RECORDING || client->task_created) return ONESAY_ERR_PROTOCOL;
            memcpy(client->binding.task_id, event->task_id, sizeof(client->binding.task_id));
            client->task_created = true;
            break;
        case ONESAY_EVENT_TASK_STARTED:
            if ((client->state != ONESAY_CLIENT_RECORDING && client->state != ONESAY_CLIENT_FINALIZING) ||
                !client->task_created) return ONESAY_ERR_PROTOCOL;
            break;
        case ONESAY_EVENT_ARTIFACT_DELTA:
            if ((client->state != ONESAY_CLIENT_RECORDING && client->state != ONESAY_CLIENT_FINALIZING) ||
                !client->task_created ||
                event->artifact_revision == 0U || event->artifact_revision <= client->last_artifact_revision ||
                event->content_length == 0U || client->artifact_finalized) return ONESAY_ERR_PROTOCOL;
            memcpy(client->binding.artifact_id, event->artifact_id, sizeof(client->binding.artifact_id));
            client->last_artifact_revision = event->artifact_revision;
            break;
        case ONESAY_EVENT_SIGNAL_ENDED:
            if (client->state != ONESAY_CLIENT_FINALIZING) return ONESAY_ERR_PROTOCOL;
            break;
        case ONESAY_EVENT_ARTIFACT_FINALIZED:
            if (client->artifact_finalized && event->artifact_revision == client->last_artifact_revision) {
                deliver = false;
                break;
            }
            if (client->state != ONESAY_CLIENT_FINALIZING || !client->task_created || client->artifact_finalized ||
                event->artifact_revision == 0U || event->artifact_revision <= client->last_artifact_revision ||
                event->content_length == 0U) return ONESAY_ERR_PROTOCOL;
            client->last_artifact_revision = event->artifact_revision;
            client->artifact_finalized = true;
            memcpy(client->binding.artifact_id, event->artifact_id, sizeof(client->binding.artifact_id));
            break;
        case ONESAY_EVENT_TASK_COMPLETED:
            if (client->task_completed) {
                deliver = false;
                break;
            }
            if (client->state != ONESAY_CLIENT_FINALIZING || !client->task_created || !client->artifact_finalized) return ONESAY_ERR_PROTOCOL;
            client->state = ONESAY_CLIENT_COMPLETED;
            client->task_completed = true;
            break;
        case ONESAY_EVENT_PONG:
            if (client->state == ONESAY_CLIENT_DISCONNECTED) return ONESAY_ERR_PROTOCOL;
            // The transport keeps its protocol heartbeat after a runtime failure:
            // a late PONG there is benign and not delivered.
            if (client->state == ONESAY_CLIENT_FAILED) deliver = false;
            break;
        case ONESAY_EVENT_SIGNAL_FAILED:
        case ONESAY_EVENT_TASK_FAILED:
            if (client->state == ONESAY_CLIENT_DISCONNECTED || client->state == ONESAY_CLIENT_COMPLETED ||
                client->state == ONESAY_CLIENT_FAILED || event->error == ONESAY_OK) return ONESAY_ERR_PROTOCOL;
            fail_client(client);
            break;
        case ONESAY_EVENT_TASK_CANCELLED:
            if (client->state == ONESAY_CLIENT_DISCONNECTED || client->state == ONESAY_CLIENT_COMPLETED ||
                client->state == ONESAY_CLIENT_FAILED) return ONESAY_ERR_PROTOCOL;
            fail_client(client);
            break;
        case ONESAY_EVENT_ERROR:
            if (client->state == ONESAY_CLIENT_DISCONNECTED || client->state == ONESAY_CLIENT_COMPLETED || client->state == ONESAY_CLIENT_FAILED) return ONESAY_ERR_PROTOCOL;
            // Capacity denial and a sequence gap preserve unacknowledged PCM.
            // The caller chooses bounded replay; receiving an error emits no I/O.
            // Exact canonical codes matter: shared enums do not grant recovery.
            if ((client->state == ONESAY_CLIENT_RECORDING || client->state == ONESAY_CLIENT_FINALIZING) &&
                event->retryable &&
                ((event->error == ONESAY_ERR_RATE_LIMITED && event->content_length == sizeof("rate_limited") - 1U &&
                  memcmp(event->content, "rate_limited", sizeof("rate_limited") - 1U) == 0) ||
                 (event->error == ONESAY_ERR_PROTOCOL && event->content_length == sizeof("sequence_gap") - 1U &&
                  memcmp(event->content, "sequence_gap", sizeof("sequence_gap") - 1U) == 0))) break;
            fail_client(client);
            break;
        default:
            return ONESAY_ERR_INVALID_ARG;
    }
    client->has_event_sequence = true;
    client->last_event_sequence = event->event_sequence;
    if (!deliver) return ONESAY_OK;
    result = enqueue_event(client, event);
    if (result != ONESAY_OK) fail_client(client);
    return result;
}

onesay_err_t onesay_client_dispatch(onesay_client_t *client, size_t max_events, size_t *dispatched) {
    onesay_event_t *event;
    size_t count = 0U;
    if (client == NULL || dispatched == NULL || !client->initialized || client->dispatching || max_events == 0U) return ONESAY_ERR_INVALID_ARG;
    client->dispatching = true;
    while (count < max_events && client->event_count > 0U) {
        event = &client->event_slots[client->event_head];
        client->config.event_handler(client, event, client->config.event_user_data);
        secure_zero(event, sizeof(*event));
        client->event_head = (client->event_head + 1U) % client->event_capacity;
        client->event_count--;
        count++;
    }
    client->dispatching = false;
    *dispatched = count;
    return ONESAY_OK;
}

onesay_err_t onesay_client_disconnect(onesay_client_t *client) {
    onesay_err_t result;
    if (client == NULL || !client->initialized || client->dispatching || client->state == ONESAY_CLIENT_DISCONNECTED) return ONESAY_ERR_INVALID_ARG;
    result = client->config.transport.close(client->config.transport.context);
    if (result != ONESAY_OK) return result;
    client->state = ONESAY_CLIENT_DISCONNECTED;
    return ONESAY_OK;
}

onesay_err_t onesay_client_factory_reset(onesay_client_t *client) {
    onesay_err_t result;
    if (client == NULL || !client->initialized || client->dispatching || client->state != ONESAY_CLIENT_DISCONNECTED) return ONESAY_ERR_INVALID_ARG;
    result = client->config.credential_store.erase(client->config.credential_store.context);
    if (result == ONESAY_OK) reset_session(client);
    return result;
}

void onesay_client_deinit(onesay_client_t *client) {
    if (client == NULL || !client->initialized || client->dispatching) return;
    reset_session(client);
    secure_zero(client, sizeof(*client));
}
