#include "onesay_esp32_events.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "json.h"
#include "message_id.h"
#include "onesay_control_contract.h"

_Static_assert(ONESAY_JSON_TOKEN_LIMIT == ONESAY_ESP32_EVENT_TOKEN_LIMIT, "Event JSON token limit differs");
_Static_assert(ONESAY_JSON_DEPTH_LIMIT == ONESAY_ESP32_EVENT_DEPTH_LIMIT, "Event JSON depth limit differs");

static bool copy_id_field(
    const onesay_json_document_t *document,
    int object_index,
    const char *field,
    const char *prefix,
    char *output
) {
    size_t length = 0U;
    const int index = onesay_json_field_index(document, object_index, field);
    return index >= 0 && onesay_json_copy_json_string(document, index, output, ONESAY_MAX_RESOURCE_ID_BYTES, &length) &&
        onesay_json_valid_resource_id(output, prefix);
}

static bool copy_principal_id_field(
    const onesay_json_document_t *document,
    int object_index,
    const char *field,
    char *output
) {
    size_t length = 0U;
    const int index = onesay_json_field_index(document, object_index, field);
    if (index < 0 || !onesay_json_copy_json_string(document, index, output, ONESAY_MAX_RESOURCE_ID_BYTES, &length)) return false;
    return onesay_json_valid_resource_id(output, "usr_") || onesay_json_valid_resource_id(output, "dev_") ||
        onesay_json_valid_resource_id(output, "svc_") || onesay_json_valid_resource_id(output, "agt_");
}

static bool uint_field(
    const onesay_json_document_t *document,
    int object_index,
    const char *field,
    uint64_t *value
) {
    const int index = onesay_json_field_index(document, object_index, field);
    return index >= 0 && onesay_json_parse_uint64(document, index, value);
}

static bool bool_field(
    const onesay_json_document_t *document,
    int object_index,
    const char *field,
    bool *value
) {
    const int index = onesay_json_field_index(document, object_index, field);
    return index >= 0 && onesay_json_parse_bool(document, index, value);
}

static bool optional_single_object(
    const onesay_json_document_t *document,
    int array_index,
    int *object_index,
    bool *present
) {
    int index;
    int found = -1;
    if (document == NULL || object_index == NULL || present == NULL || array_index < 0 ||
        array_index >= document->count || document->tokens[array_index].type != JSMN_ARRAY ||
        document->tokens[array_index].size > 1) return false;
    for (index = 0; index < document->count; index++) {
        if (document->tokens[index].parent != array_index) continue;
        if (found >= 0 || document->tokens[index].type != JSMN_OBJECT) return false;
        found = index;
    }
    if ((found >= 0 ? 1 : 0) != document->tokens[array_index].size) return false;
    *object_index = found;
    *present = found >= 0;
    return true;
}

static bool valid_trace_id(const char *value, size_t length) {
    return length == 32U && onesay_json_valid_resource_id(value, "trace_");
}

/* A server error code is lower snake case, as every registered one is: a letter, then letters, digits and underscores, at most 64. */
#define ONESAY_ESP32_ERROR_CODE_MAX_LENGTH 64U

static bool error_code_grammar(const char *code, size_t length) {
    size_t index;
    if (length == 0U || length > ONESAY_ESP32_ERROR_CODE_MAX_LENGTH || code[0] < 'a' || code[0] > 'z') return false;
    for (index = 1U; index < length; index++) {
        const char character = code[index];
        if (!((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9') || character == '_')) return false;
    }
    return true;
}

/* Codes whose class predates the registry rules below and differs from them. Applications already read these classes, so they stay. */
static const struct {
    const char *code;
    onesay_err_t error;
} kept_error_classes[] = {
    {"message_invalid", ONESAY_ERR_PROTOCOL},
    {"task_cancelled", ONESAY_ERR_PROTOCOL},
    {"resource_state_invalid", ONESAY_ERR_PROTOCOL},
    {"signal_not_found", ONESAY_ERR_PROTOCOL},
    {"provider_rate_limited", ONESAY_ERR_RATE_LIMITED},
};

/* The class of a Task WSS error code, read from the generated error registry (onesay_control_error_find, the table the Control client
 * reads). The event always keeps the exact code, so an application can tell apart two codes of one class; the runtime's own recovery
 * reads rate_limited and sequence_gap by class and exact code.
 *   1. A code in kept_error_classes keeps its class.
 *   2. A registered code is the value whose canonical code it is; else, registered as 503 and retryable, ONESAY_ERR_SERVICE_UNAVAILABLE,
 *      as the Control client reads it; else its category's value: authentication ONESAY_ERR_AUTH, authorization and the agent
 *      category (Consent and Delegation refusals) ONESAY_ERR_GRANT, a retryable quota and rate code ONESAY_ERR_RATE_LIMITED (a class
 *      an application waits on and repeats), task provider ONESAY_ERR_PROVIDER, protocol ONESAY_ERR_PROTOCOL; else 401
 *      ONESAY_ERR_AUTH and 403 ONESAY_ERR_GRANT.
 *   3. Any other code is ONESAY_ERR_INVALID_ARG, the class the Control client gives a registered code outside its classes; it is never
 *      retried by class. That covers a quota and rate code that is not retryable (budget_exceeded, money exhaustion, and
 *      quota_exceeded, which an application tells by its exact code, as from a Control call), a validation, request or resource
 *      refusal, and a code this registry does not list (a later contract protocol's).
 * Only a code that is not lower snake case is refused (ONESAY_OK). */
static onesay_err_t map_error_code(const char *code, size_t length) {
    const onesay_control_error_definition_t *definition;
    size_t index;
    int value;
    if (!error_code_grammar(code, length)) return ONESAY_OK;
    for (index = 0U; index < sizeof(kept_error_classes) / sizeof(kept_error_classes[0]); index++) {
        if (strcmp(code, kept_error_classes[index].code) == 0) return kept_error_classes[index].error;
    }
    definition = onesay_control_error_find(code);
    if (definition == NULL) return ONESAY_ERR_INVALID_ARG;
    for (value = ONESAY_ERR_INVALID_ARG; value <= ONESAY_ERR_SERVICE_UNAVAILABLE; value++) {
        if (strcmp(onesay_error_canonical_code((onesay_err_t)value), code) == 0) return (onesay_err_t)value;
    }
    if (definition->http_status == 503 && definition->retryable) return ONESAY_ERR_SERVICE_UNAVAILABLE;
    if (strcmp(definition->category, "authentication") == 0) return ONESAY_ERR_AUTH;
    if (strcmp(definition->category, "authorization") == 0 || strcmp(definition->category, "agent") == 0) return ONESAY_ERR_GRANT;
    if (strcmp(definition->category, "quota_rate") == 0 && definition->retryable) return ONESAY_ERR_RATE_LIMITED;
    if (strcmp(definition->category, "task_provider") == 0) return ONESAY_ERR_PROVIDER;
    if (strcmp(definition->category, "protocol") == 0) return ONESAY_ERR_PROTOCOL;
    if (definition->http_status == 401) return ONESAY_ERR_AUTH;
    if (definition->http_status == 403) return ONESAY_ERR_GRANT;
    return ONESAY_ERR_INVALID_ARG;
}

/* The registry's retryable for an event that carries no retryable member (task.failed, signal.failed); false for an unlisted code. */
static bool registered_retryable(const char *code) {
    const onesay_control_error_definition_t *definition = onesay_control_error_find(code);
    return definition != NULL && definition->retryable;
}

static bool decode_error_code(
    const onesay_json_document_t *document,
    int object_index,
    onesay_event_t *event
) {
    char code[80];
    size_t length = 0U;
    memset(code, 0, sizeof(code));
    if (!onesay_json_copy_small_string_field(document, object_index, "code", code, sizeof(code), &length)) return false;
    event->error = map_error_code(code, length);
    if (event->error == ONESAY_OK || length > ONESAY_MAX_EVENT_CONTENT_BYTES) {
        onesay_json_secure_zero(code, sizeof(code));
        return false;
    }
    memcpy(event->content, code, length + 1U);
    event->content_length = length;
    onesay_json_secure_zero(code, sizeof(code));
    return true;
}

/* The contract protocol this SDK compiles: its capability and method reports send "protocol_version":"5" (control/client.c). */
#define ONESAY_ESP32_SDK_CONTRACT_PROTOCOL 5U

/* From contract protocol 4 the welcome also carries contract_protocol, the negotiated protocol, as LiveKit's JoinResponse
 * server_info.protocol. The upgrade URL declares no protocol, so the service negotiates the lowest protocol it serves; the member is
 * absent below protocol 4 and is accepted only as this SDK's protocol, the only view this decoder reads. */
static bool welcome_contract_protocol_valid(const onesay_json_document_t *document, int data_index) {
    uint64_t contract_protocol;
    const int index = onesay_json_field_index(document, data_index, "contract_protocol");
    return index == -1 || (index >= 0 && onesay_json_parse_uint64(document, index, &contract_protocol) &&
        contract_protocol == ONESAY_ESP32_SDK_CONTRACT_PROTOCOL);
}

static bool decode_connection_welcome(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {
        "connection_id", "project_id", "environment_id", "principal_id", "room_id",
        "heartbeat_interval_ms", "connection_timeout_ms", "max_audio_frame_ms", "protocol_version", "contract_protocol"
    };
    char protocol_version[4];
    size_t protocol_length = 0U;
    uint64_t heartbeat_interval_ms;
    uint64_t connection_timeout_ms;
    uint64_t max_audio_frame_ms;
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        welcome_contract_protocol_valid(document, data_index) &&
        copy_id_field(document, data_index, "connection_id", "conn_", event->connection_id) &&
        copy_id_field(document, data_index, "project_id", "prj_", event->project_id) &&
        copy_id_field(document, data_index, "environment_id", "penv_", event->environment_id) &&
        copy_principal_id_field(document, data_index, "principal_id", event->principal_id) &&
        copy_id_field(document, data_index, "room_id", "room_", event->room_id) &&
        uint_field(document, data_index, "heartbeat_interval_ms", &heartbeat_interval_ms) && heartbeat_interval_ms == 15000U &&
        uint_field(document, data_index, "connection_timeout_ms", &connection_timeout_ms) && connection_timeout_ms == 45000U &&
        uint_field(document, data_index, "max_audio_frame_ms", &max_audio_frame_ms) && max_audio_frame_ms == 500U &&
        onesay_json_copy_small_string_field(document, data_index, "protocol_version", protocol_version, sizeof(protocol_version), &protocol_length) &&
        strcmp(protocol_version, "1") == 0;
}

static bool valid_resume_token(const char *value, size_t length) {
    size_t index;
    if (value == NULL || length < 24U || length >= ONESAY_MAX_RESUME_TOKEN_BYTES ||
        memcmp(value, "rsm_", 4U) != 0) return false;
    for (index = 4U; index < length; index++) {
        const char character = value[index];
        if (!((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
            (character >= '0' && character <= '9') || character == '-' || character == '_')) return false;
    }
    return true;
}

static bool decode_room_joined(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"room_id", "participant_id", "resume_token"};
    size_t resume_length = 0U;
    bool valid;
    valid = onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        copy_id_field(document, data_index, "room_id", "room_", event->room_id) &&
        copy_id_field(document, data_index, "participant_id", "part_", event->participant_id) &&
        onesay_json_copy_small_string_field(document, data_index, "resume_token", event->resume_token, sizeof(event->resume_token), &resume_length) &&
        valid_resume_token(event->resume_token, resume_length);
    if (valid) event->resume_token_length = resume_length;
    else onesay_json_secure_zero(event->resume_token, sizeof(event->resume_token));
    return valid;
}

static bool decode_room_left(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"room_id"};
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        copy_id_field(document, data_index, "room_id", "room_", event->room_id);
}

static bool decode_participant_event(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"room_id", "participant_id"};
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        copy_id_field(document, data_index, "room_id", "room_", event->room_id) &&
        copy_id_field(document, data_index, "participant_id", "part_", event->participant_id);
}

static bool decode_connection_resume_rejected(
    const onesay_json_document_t *document,
    int data_index,
    onesay_event_t *event
) {
    static const char *const fields[] = {"code", "retryable"};
    bool retryable = true;
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        bool_field(document, data_index, "retryable", &retryable) && !retryable &&
        decode_error_code(document, data_index, event) && event->error == ONESAY_ERR_RESUME_REJECTED;
}

static bool decode_connection_resumed(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"participant_id", "signalStreams", "tasks"};
    static const char *const stream_fields[] = {
        "signal_stream_id", "stream_handle", "ack_available", "highest_contiguous_sequence", "highest_contiguous_sample"
    };
    static const char *const task_fields[] = {"task_id", "signal_stream_id", "status"};
    const int streams_index = onesay_json_field_index(document, data_index, "signalStreams");
    const int tasks_index = onesay_json_field_index(document, data_index, "tasks");
    int stream_index = -1;
    int task_index = -1;
    bool stream_present = false;
    bool task_present = false;
    bool ack_available = false;
    uint64_t stream_handle = 0U;
    uint64_t sequence = 0U;
    uint64_t sample = 0U;
    char task_signal_stream_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char status[24];
    size_t status_length = 0U;
    memset(task_signal_stream_id, 0, sizeof(task_signal_stream_id));
    memset(status, 0, sizeof(status));
    if (!onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) ||
        !copy_id_field(document, data_index, "participant_id", "part_", event->participant_id) ||
        !optional_single_object(document, streams_index, &stream_index, &stream_present) ||
        !optional_single_object(document, tasks_index, &task_index, &task_present)) return false;
    if (stream_present) {
        if (!onesay_json_object_has_only_fields(document, stream_index, stream_fields, sizeof(stream_fields) / sizeof(stream_fields[0])) ||
            !copy_id_field(document, stream_index, "signal_stream_id", "sig_", event->signal_stream_id) ||
            !uint_field(document, stream_index, "stream_handle", &stream_handle) || stream_handle == 0U || stream_handle > UINT32_MAX ||
            !bool_field(document, stream_index, "ack_available", &ack_available) ||
            !uint_field(document, stream_index, "highest_contiguous_sequence", &sequence) || sequence > UINT32_MAX ||
            !uint_field(document, stream_index, "highest_contiguous_sample", &sample)) return false;
        event->stream_handle = (uint32_t)stream_handle;
        event->contiguous_sequence = (uint32_t)sequence;
        event->contiguous_sample = sample;
        event->ack_available = ack_available;
        event->has_signal_checkpoint = true;
    }
    if (task_present) {
        if (!stream_present ||
            !onesay_json_object_has_only_fields(document, task_index, task_fields, sizeof(task_fields) / sizeof(task_fields[0])) ||
            !copy_id_field(document, task_index, "task_id", "task_", event->task_id) ||
            !copy_id_field(document, task_index, "signal_stream_id", "sig_", task_signal_stream_id) ||
            strcmp(task_signal_stream_id, event->signal_stream_id) != 0 ||
            !onesay_json_copy_small_string_field(document, task_index, "status", status, sizeof(status), &status_length) ||
            !(strcmp(status, "waiting_input") == 0 || strcmp(status, "running") == 0 ||
                strcmp(status, "finalizing") == 0 || strcmp(status, "completed") == 0 ||
                strcmp(status, "failed") == 0 || strcmp(status, "cancelled") == 0 || strcmp(status, "expired") == 0)) return false;
        event->has_task_checkpoint = true;
        if (strcmp(status, "waiting_input") == 0) event->task_checkpoint = ONESAY_TASK_CHECKPOINT_WAITING_INPUT;
        else if (strcmp(status, "running") == 0) event->task_checkpoint = ONESAY_TASK_CHECKPOINT_RUNNING;
        else if (strcmp(status, "finalizing") == 0) event->task_checkpoint = ONESAY_TASK_CHECKPOINT_FINALIZING;
        else if (strcmp(status, "completed") == 0) event->task_checkpoint = ONESAY_TASK_CHECKPOINT_COMPLETED;
        else if (strcmp(status, "failed") == 0) event->task_checkpoint = ONESAY_TASK_CHECKPOINT_FAILED;
        else if (strcmp(status, "cancelled") == 0) event->task_checkpoint = ONESAY_TASK_CHECKPOINT_CANCELLED;
        else event->task_checkpoint = ONESAY_TASK_CHECKPOINT_EXPIRED;
    }
    onesay_json_secure_zero(task_signal_stream_id, sizeof(task_signal_stream_id));
    onesay_json_secure_zero(status, sizeof(status));
    return true;
}

static bool decode_task_created(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"task_id", "signal_stream_id", "status", "profile"};
    char status[24];
    char profile[32];
    size_t status_length = 0U;
    size_t profile_length = 0U;
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        copy_id_field(document, data_index, "task_id", "task_", event->task_id) &&
        copy_id_field(document, data_index, "signal_stream_id", "sig_", event->signal_stream_id) &&
        onesay_json_copy_small_string_field(document, data_index, "status", status, sizeof(status), &status_length) &&
        strcmp(status, "waiting_input") == 0 &&
        onesay_json_copy_small_string_field(document, data_index, "profile", profile, sizeof(profile), &profile_length) &&
        strcmp(profile, "dictation.v1") == 0;
}

static bool decode_pong(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"server_time"};
    char server_time[40];
    size_t length = 0U;
    (void)event;
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        onesay_json_copy_small_string_field(document, data_index, "server_time", server_time, sizeof(server_time), &length) &&
        onesay_json_valid_timestamp(server_time, length);
}

static bool decode_empty_data(const onesay_json_document_t *document, int data_index) {
    return document != NULL && data_index >= 0 && data_index < document->count &&
        document->tokens[data_index].type == JSMN_OBJECT && document->tokens[data_index].size == 0;
}

static bool decode_signal_opened(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {
        "publication_id", "signal_stream_id", "stream_handle", "initial_sequence", "recommended_frame_ms", "max_frame_ms"
    };
    uint64_t stream_handle;
    uint64_t initial_sequence;
    uint64_t recommended_frame_ms;
    uint64_t max_frame_ms;
    if (!onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) ||
        !copy_id_field(document, data_index, "publication_id", "pub_", event->publication_id) ||
        !copy_id_field(document, data_index, "signal_stream_id", "sig_", event->signal_stream_id) ||
        !uint_field(document, data_index, "stream_handle", &stream_handle) || stream_handle == 0U || stream_handle > UINT32_MAX ||
        !uint_field(document, data_index, "initial_sequence", &initial_sequence) || initial_sequence != 0U ||
        !uint_field(document, data_index, "recommended_frame_ms", &recommended_frame_ms) || recommended_frame_ms != 40U ||
        !uint_field(document, data_index, "max_frame_ms", &max_frame_ms) || max_frame_ms != 500U) return false;
    event->stream_handle = (uint32_t)stream_handle;
    return true;
}

static bool decode_audio_ack(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {
        "signal_stream_id", "stream_handle", "highest_contiguous_sequence", "highest_contiguous_sample", "received_audio_ms"
    };
    uint64_t stream_handle;
    uint64_t sequence;
    uint64_t sample;
    uint64_t audio_ms;
    if (!onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) ||
        !copy_id_field(document, data_index, "signal_stream_id", "sig_", event->signal_stream_id) ||
        !uint_field(document, data_index, "stream_handle", &stream_handle) || stream_handle == 0U || stream_handle > UINT32_MAX ||
        !uint_field(document, data_index, "highest_contiguous_sequence", &sequence) || sequence > UINT32_MAX ||
        !uint_field(document, data_index, "highest_contiguous_sample", &sample) ||
        !uint_field(document, data_index, "received_audio_ms", &audio_ms) || audio_ms != sample / 16U) return false;
    event->stream_handle = (uint32_t)stream_handle;
    event->contiguous_sequence = (uint32_t)sequence;
    event->contiguous_sample = sample;
    return true;
}

static bool decode_task_started(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"task_id", "status"};
    char status[16];
    size_t length = 0U;
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        copy_id_field(document, data_index, "task_id", "task_", event->task_id) &&
        onesay_json_copy_small_string_field(document, data_index, "status", status, sizeof(status), &length) &&
        strcmp(status, "running") == 0;
}

static bool decode_artifact(
    const onesay_json_document_t *document,
    int data_index,
    onesay_event_t *event,
    bool finalized
) {
    static const char *const delta_fields[] = {
        "task_id", "signal_stream_id", "artifact_id", "revision", "text", "language", "stable_prefix_chars"
    };
    static const char *const final_fields[] = {
        "task_id", "signal_stream_id", "artifact_id", "revision", "text", "language", "audio_ms"
    };
    const char *const *fields = finalized ? final_fields : delta_fields;
    const size_t field_count = finalized
        ? sizeof(final_fields) / sizeof(final_fields[0])
        : sizeof(delta_fields) / sizeof(delta_fields[0]);
    char language[36];
    size_t language_length = 0U;
    uint64_t revision;
    uint64_t terminal_value;
    if (!onesay_json_object_has_only_fields(document, data_index, fields, field_count) ||
        !copy_id_field(document, data_index, "task_id", "task_", event->task_id) ||
        !copy_id_field(document, data_index, "signal_stream_id", "sig_", event->signal_stream_id) ||
        !copy_id_field(document, data_index, "artifact_id", "art_", event->artifact_id) ||
        !uint_field(document, data_index, "revision", &revision) || revision == 0U ||
        !onesay_json_copy_small_string_field(document, data_index, "text", event->content, sizeof(event->content), &event->content_length) ||
        event->content_length == 0U ||
        !onesay_json_copy_small_string_field(document, data_index, "language", language, sizeof(language), &language_length) ||
        language_length == 0U ||
        !uint_field(document, data_index, finalized ? "audio_ms" : "stable_prefix_chars", &terminal_value) ||
        (!finalized && terminal_value > onesay_json_utf8_codepoint_count(event->content, event->content_length))) return false;
    event->artifact_revision = revision;
    return true;
}

static bool decode_signal_ended(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"signal_stream_id"};
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        copy_id_field(document, data_index, "signal_stream_id", "sig_", event->signal_stream_id);
}

static bool decode_task_completed(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"task_id", "status", "result", "usage"};
    static const char *const result_fields[] = {"artifact_id"};
    static const char *const usage_fields[] = {"audio_input_ms", "output_characters"};
    char status[16];
    size_t status_length = 0U;
    uint64_t ignored;
    const int result_index = onesay_json_field_index(document, data_index, "result");
    const int usage_index = onesay_json_field_index(document, data_index, "usage");
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        copy_id_field(document, data_index, "task_id", "task_", event->task_id) &&
        onesay_json_copy_small_string_field(document, data_index, "status", status, sizeof(status), &status_length) &&
        strcmp(status, "completed") == 0 && result_index >= 0 && usage_index >= 0 &&
        onesay_json_object_has_only_fields(document, result_index, result_fields, sizeof(result_fields) / sizeof(result_fields[0])) &&
        copy_id_field(document, result_index, "artifact_id", "art_", event->artifact_id) &&
        onesay_json_object_has_only_fields(document, usage_index, usage_fields, sizeof(usage_fields) / sizeof(usage_fields[0])) &&
        uint_field(document, usage_index, "audio_input_ms", &ignored) &&
        uint_field(document, usage_index, "output_characters", &ignored);
}

static bool decode_failed(
    const onesay_json_document_t *document,
    int data_index,
    onesay_event_t *event,
    bool signal
) {
    static const char *const signal_fields[] = {"signal_stream_id", "error"};
    static const char *const task_fields[] = {"task_id", "status", "error"};
    static const char *const error_fields[] = {"code"};
    const int error_index = onesay_json_field_index(document, data_index, "error");
    char status[16];
    size_t status_length = 0U;
    if (signal) {
        if (!onesay_json_object_has_only_fields(document, data_index, signal_fields, sizeof(signal_fields) / sizeof(signal_fields[0])) ||
            !copy_id_field(document, data_index, "signal_stream_id", "sig_", event->signal_stream_id)) return false;
    } else if (!onesay_json_object_has_only_fields(document, data_index, task_fields, sizeof(task_fields) / sizeof(task_fields[0])) ||
        !copy_id_field(document, data_index, "task_id", "task_", event->task_id) ||
        !onesay_json_copy_small_string_field(document, data_index, "status", status, sizeof(status), &status_length) ||
        strcmp(status, "failed") != 0) return false;
    if (error_index < 0 ||
        !onesay_json_object_has_only_fields(document, error_index, error_fields, sizeof(error_fields) / sizeof(error_fields[0])) ||
        !decode_error_code(document, error_index, event)) return false;
    event->retryable = registered_retryable(event->content);
    return true;
}

static bool decode_task_cancelled(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"task_id", "status"};
    char status[16];
    size_t length = 0U;
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        copy_id_field(document, data_index, "task_id", "task_", event->task_id) &&
        onesay_json_copy_small_string_field(document, data_index, "status", status, sizeof(status), &length) &&
        strcmp(status, "cancelled") == 0;
}

static bool decode_protocol_error(const onesay_json_document_t *document, int data_index, onesay_event_t *event) {
    static const char *const fields[] = {"code", "retryable"};
    return onesay_json_object_has_only_fields(document, data_index, fields, sizeof(fields) / sizeof(fields[0])) &&
        bool_field(document, data_index, "retryable", &event->retryable) && decode_error_code(document, data_index, event);
}

onesay_err_t onesay_esp32_decode_event(
    const char *message,
    size_t message_length,
    onesay_event_t *event
) {
    static const char *const envelope_fields[] = {"v", "type", "id", "trace_id", "sent_at", "event_sequence", "data"};
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    char version[4];
    char type[32];
    char message_id[129];
    char trace_id[129];
    char sent_at[40];
    size_t version_length = 0U;
    size_t type_length = 0U;
    size_t message_id_length = 0U;
    size_t trace_id_length = 0U;
    size_t sent_at_length = 0U;
    uint64_t sequence;
    int data_index;
    int trace_index;
    bool valid = false;
    if (event == NULL) return ONESAY_ERR_INVALID_ARG;
    memset(event, 0, sizeof(*event));
    if (!onesay_json_parse_document(message, message_length, ONESAY_ESP32_EVENT_MESSAGE_BYTES, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) ||
        !onesay_json_object_has_only_fields(&document, 0, envelope_fields, sizeof(envelope_fields) / sizeof(envelope_fields[0])) ||
        !onesay_json_copy_small_string_field(&document, 0, "v", version, sizeof(version), &version_length) || strcmp(version, "1") != 0 ||
        !onesay_json_copy_small_string_field(&document, 0, "type", type, sizeof(type), &type_length) || type_length == 0U ||
        !onesay_json_copy_small_string_field(&document, 0, "id", message_id, sizeof(message_id), &message_id_length) ||
        !onesay_valid_message_id(message_id, message_id_length) ||
        !onesay_json_copy_small_string_field(&document, 0, "sent_at", sent_at, sizeof(sent_at), &sent_at_length) ||
        !onesay_json_valid_timestamp(sent_at, sent_at_length) ||
        !uint_field(&document, 0, "event_sequence", &sequence) || sequence == 0U ||
        (data_index = onesay_json_field_index(&document, 0, "data")) < 0 || document.tokens[data_index].type != JSMN_OBJECT) {
        onesay_json_secure_zero(&document, sizeof(document));
    onesay_json_secure_zero(tokens, sizeof(tokens));
        return ONESAY_ERR_PROTOCOL;
    }
    trace_index = onesay_json_field_index(&document, 0, "trace_id");
    if (trace_index == -2 || (trace_index >= 0 &&
        (!onesay_json_copy_json_string(&document, trace_index, trace_id, sizeof(trace_id), &trace_id_length) ||
            !valid_trace_id(trace_id, trace_id_length)))) {
        onesay_json_secure_zero(&document, sizeof(document));
    onesay_json_secure_zero(tokens, sizeof(tokens));
        onesay_json_secure_zero(trace_id, sizeof(trace_id));
        return ONESAY_ERR_PROTOCOL;
    }
    event->event_sequence = sequence;
    if (strcmp(type, "connection.welcome") == 0) {
        event->type = ONESAY_EVENT_CONNECTION_WELCOME;
        valid = decode_connection_welcome(&document, data_index, event);
    } else if (strcmp(type, "connection.resumed") == 0) {
        event->type = ONESAY_EVENT_CONNECTION_RESUMED;
        valid = decode_connection_resumed(&document, data_index, event);
    } else if (strcmp(type, "connection.resume_rejected") == 0) {
        event->type = ONESAY_EVENT_CONNECTION_RESUME_REJECTED;
        valid = decode_connection_resume_rejected(&document, data_index, event);
    } else if (strcmp(type, "connection.closing") == 0) {
        event->type = ONESAY_EVENT_CONNECTION_CLOSING;
        valid = decode_empty_data(&document, data_index);
    } else if (strcmp(type, "room.joined") == 0) {
        event->type = ONESAY_EVENT_ROOM_JOINED;
        valid = decode_room_joined(&document, data_index, event);
    } else if (strcmp(type, "room.left") == 0) {
        event->type = ONESAY_EVENT_ROOM_LEFT;
        valid = decode_room_left(&document, data_index, event);
    } else if (strcmp(type, "participant.joined") == 0) {
        event->type = ONESAY_EVENT_PARTICIPANT_JOINED;
        valid = decode_participant_event(&document, data_index, event);
    } else if (strcmp(type, "participant.left") == 0) {
        event->type = ONESAY_EVENT_PARTICIPANT_LEFT;
        valid = decode_participant_event(&document, data_index, event);
    } else if (strcmp(type, "signal.opened") == 0) {
        event->type = ONESAY_EVENT_SIGNAL_OPENED;
        valid = decode_signal_opened(&document, data_index, event);
    } else if (strcmp(type, "audio.ack") == 0) {
        event->type = ONESAY_EVENT_AUDIO_ACK;
        valid = decode_audio_ack(&document, data_index, event);
    } else if (strcmp(type, "task.created") == 0) {
        event->type = ONESAY_EVENT_TASK_CREATED;
        valid = decode_task_created(&document, data_index, event);
    } else if (strcmp(type, "task.started") == 0) {
        event->type = ONESAY_EVENT_TASK_STARTED;
        valid = decode_task_started(&document, data_index, event);
    } else if (strcmp(type, "artifact.delta") == 0) {
        event->type = ONESAY_EVENT_ARTIFACT_DELTA;
        valid = decode_artifact(&document, data_index, event, false);
    } else if (strcmp(type, "signal.ended") == 0) {
        event->type = ONESAY_EVENT_SIGNAL_ENDED;
        valid = decode_signal_ended(&document, data_index, event);
    } else if (strcmp(type, "artifact.finalized") == 0) {
        event->type = ONESAY_EVENT_ARTIFACT_FINALIZED;
        valid = decode_artifact(&document, data_index, event, true);
    } else if (strcmp(type, "task.completed") == 0) {
        event->type = ONESAY_EVENT_TASK_COMPLETED;
        valid = decode_task_completed(&document, data_index, event);
    } else if (strcmp(type, "signal.failed") == 0) {
        event->type = ONESAY_EVENT_SIGNAL_FAILED;
        valid = decode_failed(&document, data_index, event, true);
    } else if (strcmp(type, "task.failed") == 0) {
        event->type = ONESAY_EVENT_TASK_FAILED;
        valid = decode_failed(&document, data_index, event, false);
    } else if (strcmp(type, "task.cancelled") == 0) {
        event->type = ONESAY_EVENT_TASK_CANCELLED;
        valid = decode_task_cancelled(&document, data_index, event);
    } else if (strcmp(type, "pong") == 0) {
        event->type = ONESAY_EVENT_PONG;
        valid = decode_pong(&document, data_index, event);
    } else if (strcmp(type, "error") == 0) {
        event->type = ONESAY_EVENT_ERROR;
        valid = decode_protocol_error(&document, data_index, event);
    }
    onesay_json_secure_zero(&document, sizeof(document));
    onesay_json_secure_zero(tokens, sizeof(tokens));
    onesay_json_secure_zero(version, sizeof(version));
    onesay_json_secure_zero(type, sizeof(type));
    onesay_json_secure_zero(message_id, sizeof(message_id));
    onesay_json_secure_zero(trace_id, sizeof(trace_id));
    onesay_json_secure_zero(sent_at, sizeof(sent_at));
    if (!valid) {
        onesay_json_secure_zero(event, sizeof(*event));
        return ONESAY_ERR_PROTOCOL;
    }
    return ONESAY_OK;
}

onesay_err_t onesay_esp32_client_receive_text(
    void *client,
    const char *message,
    size_t message_length
) {
    onesay_event_t event;
    onesay_err_t result;
    onesay_client_t *runtime = (onesay_client_t *)client;
    if (runtime == NULL || !runtime->initialized || runtime->dispatching) return ONESAY_ERR_INVALID_ARG;
    memset(&event, 0, sizeof(event));
    result = onesay_esp32_decode_event(message, message_length, &event);
    if (result == ONESAY_OK) result = onesay_client_accept_event(runtime, &event);
    // A rejected envelope cannot leave the current session eligible for sends
    // or a later ACK. Preserve the replay buffer for explicit caller recovery.
    if (result == ONESAY_ERR_PROTOCOL) runtime->state = ONESAY_CLIENT_FAILED;
    onesay_json_secure_zero(&event, sizeof(event));
    return result;
}
