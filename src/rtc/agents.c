#include "onesay_esp32_agents.h"
#include "admission.h"
#define ONESAY_JSON_TOKEN_LIMIT 256U
#define ONESAY_JSON_DEPTH_LIMIT 12U
#include "../protocol/json.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum { AGENT_CREATE, AGENT_GET, AGENT_STOP } agent_operation_t;
typedef struct {
    agent_operation_t operation;
    onesay_action_agent_execution_create_input_t create;
    onesay_action_agent_execution_read_input_t target;
    onesay_rtc_agent_execution_resource_t result;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    char body[768];
} agent_workspace_t;

static bool bounded_text(const char *value, size_t capacity) {
    return value && memchr(value, '\0', capacity) != NULL;
}
static bool owned_id(const char *value, size_t capacity, const char *prefix) {
    return bounded_text(value, capacity) && onesay_json_valid_resource_id(value, prefix);
}
static bool one_of(const char *value, const char *const *items, size_t count) {
    for (size_t i = 0; i < count; ++i) if (strcmp(value, items[i]) == 0) return true;
    return false;
}
static bool exact_object(const onesay_json_document_t *d, int object,
    const char *const *fields, size_t count) {
    if (!onesay_json_object_has_only_fields(d, object, fields, count)) return false;
    for (size_t i = 0; i < count; ++i)
        if (onesay_json_field_index(d, object, fields[i]) < 0) return false;
    return true;
}
static bool text_field(const onesay_json_document_t *d, int object,
    const char *name, char *out, size_t capacity) {
    size_t length = 0;
    return onesay_json_copy_small_string_field(d, object, name, out, capacity, &length);
}
static bool is_null(const onesay_json_document_t *d, int index) {
    if (index < 0 || index >= d->count) return false;
    const jsmntok_t *t = &d->tokens[index];
    return t->type == JSMN_PRIMITIVE && t->end - t->start == 4 &&
        memcmp(d->message + t->start, "null", 4) == 0;
}
static bool safe_integer(const onesay_json_document_t *d, int index, uint64_t minimum, int64_t *out) {
    uint64_t value = 0;
    if (!onesay_json_parse_uint64(d, index, &value) || value < minimum ||
        value > UINT64_C(9007199254740991)) return false;
    *out = (int64_t)value;
    return true;
}
static bool nullable_integer(const onesay_json_document_t *d, int index, bool *present, int64_t *out) {
    *present = !is_null(d, index);
    return !*present || safe_integer(d, index, 0, out);
}
static bool timestamp_field(const onesay_json_document_t *d, int object,
    const char *name, char *out, size_t capacity) {
    return text_field(d, object, name, out, capacity) && onesay_rtc_expiry_not_after(out, out);
}
static bool nullable_timestamp(const onesay_json_document_t *d, int object,
    const char *name, bool *present, char *out, size_t capacity) {
    *present = !is_null(d, onesay_json_field_index(d, object, name));
    return !*present || timestamp_field(d, object, name, out, capacity);
}
static bool decode_publications(const onesay_json_document_t *d, int index,
    onesay_rtc_agent_execution_resource_t *out) {
    if (index < 0 || d->tokens[index].type != JSMN_ARRAY ||
        d->tokens[index].size < 1 || d->tokens[index].size > 8) return false;
    size_t count = 0;
    for (int i = index + 1; i < d->count; ++i) {
        if (d->tokens[i].parent != index) continue;
        size_t length = 0;
        if (count == 8 || !onesay_json_copy_json_string(d, i,
                out->publication_ids.value.items[count], sizeof(out->publication_ids.value.items[count]), &length) ||
            !onesay_json_valid_resource_id(out->publication_ids.value.items[count], "pub_")) return false;
        for (size_t j = 0; j < count; ++j)
            if (strcmp(out->publication_ids.value.items[j], out->publication_ids.value.items[count]) == 0) return false;
        ++count;
    }
    out->publication_ids.value.count = count;
    out->publication_ids.has_value = true;
    return count == (size_t)d->tokens[index].size;
}
static bool decode_input_connection(const onesay_json_document_t *d, int index,
    onesay_rtc_agent_execution_resource_t *out) {
    static const char *const fields[] = {"connection_id", "source_id"};
    if (!exact_object(d, index, fields, 2) ||
        !text_field(d, index, "connection_id", out->input_connection.value.connection_id,
            sizeof(out->input_connection.value.connection_id)) ||
        !onesay_json_valid_resource_id(out->input_connection.value.connection_id, "conn_") ||
        !text_field(d, index, "source_id", out->input_connection.value.source_id,
            sizeof(out->input_connection.value.source_id)) ||
        !onesay_json_valid_resource_id(out->input_connection.value.source_id, "src_")) return false;
    out->input_connection.has_value = true;
    return true;
}
static bool decode_input_selection(const onesay_json_document_t *d, int data,
    onesay_rtc_agent_execution_resource_t *out) {
    const int pub_idx = onesay_json_field_index(d, data, "publication_ids");
    const int conn_idx = onesay_json_field_index(d, data, "input_connection");
    if (conn_idx >= 0) {
        if (pub_idx >= 0 && !is_null(d, pub_idx)) return false;
        out->publication_ids.has_value = false;
        return decode_input_connection(d, conn_idx, out);
    }
    out->input_connection.has_value = false;
    return decode_publications(d, pub_idx, out);
}
static bool decode_output_publication(const onesay_json_document_t *d, int index, bool stopping,
    onesay_rtc_agent_execution_resource_t *out) {
    if (index < 0) return false;
    if (is_null(d, index)) {
        out->output_publication_id.has_value = false;
        return true;
    }
    if (stopping) return false;
    size_t length = 0;
    if (!onesay_json_copy_json_string(d, index, out->output_publication_id.value,
            sizeof(out->output_publication_id.value), &length) ||
        !onesay_json_valid_resource_id(out->output_publication_id.value, "pub_")) return false;
    out->output_publication_id.has_value = true;
    return true;
}
static bool decode_speech(const onesay_json_document_t *d, int index,
    onesay_rtc_agent_playback_speech_t *out) {
    static const char *const fields[] = {"sequence", "phase"};
    static const char *const phases[] = {"speech_created", "speech_completed", "speech_interrupted", "speech_failed"};
    return exact_object(d, index, fields, 2) &&
        safe_integer(d, onesay_json_field_index(d, index, "sequence"), 1, &out->sequence) &&
        text_field(d, index, "phase", out->phase, sizeof(out->phase)) && one_of(out->phase, phases, 4);
}
static bool decode_source(const onesay_json_document_t *d, int index,
    onesay_rtc_agent_playback_source_t *out) {
    static const char *const fields[] = {"output_epoch", "source_segment", "phase", "native_position_ms"};
    static const char *const phases[] = {"native_source_accepting", "native_source_drained", "native_source_interrupted"};
    return exact_object(d, index, fields, 4) &&
        safe_integer(d, onesay_json_field_index(d, index, "output_epoch"), 0, &out->output_epoch) &&
        safe_integer(d, onesay_json_field_index(d, index, "source_segment"), 0, &out->source_segment) &&
        text_field(d, index, "phase", out->phase, sizeof(out->phase)) && one_of(out->phase, phases, 3) &&
        nullable_integer(d, onesay_json_field_index(d, index, "native_position_ms"),
            &out->native_position_ms.has_value, &out->native_position_ms.value) &&
        (out->native_position_ms.has_value == (strcmp(out->phase, "native_source_accepting") != 0));
}
static bool decode_facts(const onesay_json_document_t *d, int index,
    onesay_rtc_agent_playback_facts_t *out) {
    static const char *const fields[] = {"output_publication_id", "output_source_id", "generated_audio_ms",
        "speech", "source", "detached", "fault", "remote_hearing", "speech_source_correlation"};
    if (!exact_object(d, index, fields, 9)) return false;
    const int speech = onesay_json_field_index(d, index, "speech");
    const int source = onesay_json_field_index(d, index, "source");
    out->speech.has_value = !is_null(d, speech);
    out->source.has_value = !is_null(d, source);
    out->fault.has_value = !is_null(d, onesay_json_field_index(d, index, "fault"));
    return text_field(d, index, "output_publication_id", out->output_publication_id, sizeof(out->output_publication_id)) &&
        onesay_json_valid_resource_id(out->output_publication_id, "pub_") &&
        text_field(d, index, "output_source_id", out->output_source_id, sizeof(out->output_source_id)) &&
        onesay_json_valid_resource_id(out->output_source_id, "src_") &&
        nullable_integer(d, onesay_json_field_index(d, index, "generated_audio_ms"),
            &out->generated_audio_ms.has_value, &out->generated_audio_ms.value) &&
        (!out->speech.has_value || decode_speech(d, speech, &out->speech.value)) &&
        (!out->source.has_value || decode_source(d, source, &out->source.value)) &&
        onesay_json_parse_bool(d, onesay_json_field_index(d, index, "detached"), &out->detached) &&
        (!out->fault.has_value || (text_field(d, index, "fault", out->fault.value, sizeof(out->fault.value)) &&
            strcmp(out->fault.value, "UNSUPPORTED_SPEECH_OBSERVATION") == 0)) &&
        text_field(d, index, "remote_hearing", out->remote_hearing, sizeof(out->remote_hearing)) &&
        strcmp(out->remote_hearing, "UNKNOWN") == 0 &&
        text_field(d, index, "speech_source_correlation", out->speech_source_correlation, sizeof(out->speech_source_correlation)) &&
        strcmp(out->speech_source_correlation, "UNKNOWN") == 0;
}
static bool decode_playback(const onesay_json_document_t *d, int index,
    onesay_rtc_agent_execution_resource_t *resource) {
    static const char *const fields[] = {"sequence", "observed_at", "expires_at", "facts"};
    resource->playback.has_value = !is_null(d, index);
    if (!resource->playback.has_value) return true;
    onesay_rtc_agent_playback_observation_t *out = &resource->playback.value;
    return strcmp(resource->desired_state, "active") == 0 && exact_object(d, index, fields, 4) &&
        safe_integer(d, onesay_json_field_index(d, index, "sequence"), 1, &out->sequence) &&
        timestamp_field(d, index, "observed_at", out->observed_at, sizeof(out->observed_at)) &&
        timestamp_field(d, index, "expires_at", out->expires_at, sizeof(out->expires_at)) &&
        onesay_rtc_expiry_not_after(resource->created_at, out->observed_at) &&
        !onesay_rtc_expiry_not_after(out->expires_at, out->observed_at) &&
        onesay_rtc_expiry_not_after(out->expires_at, resource->expires_at) &&
        decode_facts(d, onesay_json_field_index(d, index, "facts"), &out->facts);
}
static bool object_fields_valid(const onesay_json_document_t *d, int object,
    const char *const *allowed, size_t allowed_count,
    const char *const *required, size_t required_count) {
    if (!onesay_json_object_has_only_fields(d, object, allowed, allowed_count)) return false;
    for (size_t i = 0; i < required_count; ++i)
        if (onesay_json_field_index(d, object, required[i]) < 0) return false;
    return true;
}
static onesay_err_t agent_response(void *opaque, const char *body, size_t length) {
    agent_workspace_t *w = opaque;
    onesay_rtc_agent_execution_resource_t *out = &w->result;
    static const char *const envelope[] = {"data"};
    static const char *const allowed[] = {"agent_execution_id", "room_id", "app_session_id", "mode",
        "publication_ids", "input_connection", "desired_state", "observed_state", "created_at", "updated_at",
        "expires_at", "stop_requested_at", "effective_stopped_at", "output_publication_id", "playback"};
    static const char *const required[] = {"agent_execution_id", "room_id", "app_session_id", "mode",
        "desired_state", "observed_state", "created_at", "updated_at", "expires_at", "stop_requested_at",
        "effective_stopped_at", "output_publication_id", "playback"};
    static const char *const modes[] = {"pipeline", "realtime"};
    static const char *const desired[] = {"active", "stopped"};
    static const char *const observed[] = {"pending", "running", "unknown", "stopped", "failed"};
    onesay_json_document_t d = {0};
    if (!onesay_json_parse_document(body, length, ONESAY_CONTROL_RESPONSE_BYTES, &d, w->tokens, ONESAY_JSON_TOKEN_LIMIT) ||
        !exact_object(&d, 0, envelope, 1)) return ONESAY_ERR_INVALID_ARG;
    int data = onesay_json_field_index(&d, 0, "data");
#define FIELD(name) text_field(&d, data, #name, out->name, sizeof(out->name))
#define TIME(name) timestamp_field(&d, data, #name, out->name, sizeof(out->name))
    if (!object_fields_valid(&d, data, allowed, 15, required, 13) ||
        !FIELD(agent_execution_id) || !onesay_json_valid_resource_id(out->agent_execution_id, "aexec_") ||
        !FIELD(room_id) || strcmp(out->room_id, w->target.room_id) != 0 ||
        !FIELD(app_session_id) || !onesay_json_valid_resource_id(out->app_session_id, "appsess_") ||
        !FIELD(mode) || !one_of(out->mode, modes, 2) ||
        !decode_input_selection(&d, data, out) ||
        !FIELD(desired_state) || !one_of(out->desired_state, desired, 2) ||
        !FIELD(observed_state) || !one_of(out->observed_state, observed, 5) ||
        !TIME(created_at) || !TIME(updated_at) || !TIME(expires_at) ||
        !onesay_rtc_expiry_not_after(out->created_at, out->updated_at) ||
        !onesay_rtc_expiry_not_after(out->created_at, out->expires_at) ||
        !nullable_timestamp(&d, data, "stop_requested_at", &out->stop_requested_at.has_value,
            out->stop_requested_at.value, sizeof(out->stop_requested_at.value)) ||
        !nullable_timestamp(&d, data, "effective_stopped_at", &out->effective_stopped_at.has_value,
            out->effective_stopped_at.value, sizeof(out->effective_stopped_at.value))) return ONESAY_ERR_INVALID_ARG;
#undef FIELD
#undef TIME
    const bool stopping = strcmp(out->desired_state, "stopped") == 0;
    const bool stopped = strcmp(out->observed_state, "stopped") == 0;
    if (out->stop_requested_at.has_value != stopping || out->effective_stopped_at.has_value != stopped ||
        (stopped && (!stopping || !onesay_rtc_expiry_not_after(out->stop_requested_at.value, out->effective_stopped_at.value))) ||
        !decode_output_publication(&d, onesay_json_field_index(&d, data, "output_publication_id"), stopping, out) ||
        !decode_playback(&d, onesay_json_field_index(&d, data, "playback"), out)) return ONESAY_ERR_INVALID_ARG;
    if (w->operation != AGENT_CREATE) {
        return strcmp(out->agent_execution_id, w->target.agent_execution_id) == 0 &&
            (w->operation != AGENT_STOP || stopping) ? ONESAY_OK : ONESAY_ERR_INVALID_ARG;
    }
    if (strcmp(out->app_session_id, w->create.app_session_id) != 0 || strcmp(out->mode, w->create.mode) != 0 ||
        /* Neither the requested length nor a contract ceiling bounds expires_at; it is only after created_at, as in the JavaScript
         * SDK's decoder (the server's own bound decides the end). */
        !onesay_rtc_expiry_not_after(out->created_at, out->expires_at) || onesay_rtc_expiry_not_after(out->expires_at, out->created_at))
        return ONESAY_ERR_INVALID_ARG;
    if (w->create.publication_ids.has_value) {
        if (!out->publication_ids.has_value || out->input_connection.has_value ||
            out->publication_ids.value.count != w->create.publication_ids.value.count) return ONESAY_ERR_INVALID_ARG;
        for (size_t i = 0; i < out->publication_ids.value.count; ++i) {
            bool found = false;
            for (size_t j = 0; j < w->create.publication_ids.value.count; ++j)
                if (strcmp(out->publication_ids.value.items[i], w->create.publication_ids.value.items[j]) == 0) found = true;
            if (!found) return ONESAY_ERR_INVALID_ARG;
        }
    } else if (out->input_connection.has_value) {
        if (out->publication_ids.has_value ||
            strcmp(out->input_connection.value.connection_id, w->create.input_connection.value.connection_id) != 0 ||
            strcmp(out->input_connection.value.source_id, w->create.input_connection.value.source_id) != 0)
            return ONESAY_ERR_INVALID_ARG;
    } else if (!out->publication_ids.has_value || out->publication_ids.value.count != 1) {
        /* A connection-named create resolves on Control to the single active microphone publication, or echoes input_connection. */
        return ONESAY_ERR_INVALID_ARG;
    }
    return ONESAY_OK;
}
static bool validate_create(const onesay_action_agent_execution_create_input_t *c) {
    if (!owned_id(c->room_id, sizeof(c->room_id), "room_") ||
        !owned_id(c->app_session_id, sizeof(c->app_session_id), "appsess_") ||
        !bounded_text(c->mode, sizeof(c->mode)) ||
        (strcmp(c->mode, "pipeline") != 0 && strcmp(c->mode, "realtime") != 0) ||
        c->publication_ids.has_value == c->input_connection.has_value ||
        (c->max_duration_seconds.has_value && (c->max_duration_seconds.value < 1 || c->max_duration_seconds.value > 1200)) ||
        (c->result_profile.has_value && (!bounded_text(c->result_profile.value, sizeof(c->result_profile.value)) ||
            strcmp(c->result_profile.value, "rtc.transcription.v1") != 0 || strcmp(c->mode, "pipeline") != 0)) ||
        (c->summary_profile.has_value && (!bounded_text(c->summary_profile.value, sizeof(c->summary_profile.value)) ||
            strcmp(c->summary_profile.value, "summary.v1") != 0))) return false;
    if (c->publication_ids.has_value) {
        if (c->publication_ids.value.count < 1 || c->publication_ids.value.count > 8) return false;
        for (size_t i = 0; i < c->publication_ids.value.count; ++i) {
            if (!owned_id(c->publication_ids.value.items[i], sizeof(c->publication_ids.value.items[i]), "pub_")) return false;
            for (size_t j = 0; j < i; ++j)
                if (strcmp(c->publication_ids.value.items[i], c->publication_ids.value.items[j]) == 0) return false;
        }
    } else {
        if (!owned_id(c->input_connection.value.connection_id, sizeof(c->input_connection.value.connection_id), "conn_") ||
            !owned_id(c->input_connection.value.source_id, sizeof(c->input_connection.value.source_id), "src_")) return false;
    }
    return true;
}
static bool create_body(agent_workspace_t *w, size_t *length) {
    const onesay_action_agent_execution_create_input_t *c = &w->create;
    int n = snprintf(w->body, sizeof(w->body),
        "{\"room_id\":\"%s\",\"app_session_id\":\"%s\",\"mode\":\"%s\"",
        c->room_id, c->app_session_id, c->mode);
    if (n < 0 || (size_t)n >= sizeof(w->body)) return false;
    size_t used = (size_t)n;
    if (c->publication_ids.has_value) {
        n = snprintf(w->body + used, sizeof(w->body) - used, ",\"publication_ids\":[");
        if (n < 0 || (size_t)n >= sizeof(w->body) - used) return false;
        used += (size_t)n;
        for (size_t i = 0; i < c->publication_ids.value.count; ++i) {
            n = snprintf(w->body + used, sizeof(w->body) - used, "%s\"%s\"", i ? "," : "", c->publication_ids.value.items[i]);
            if (n < 0 || (size_t)n >= sizeof(w->body) - used) return false;
            used += (size_t)n;
        }
        n = snprintf(w->body + used, sizeof(w->body) - used, "]");
        if (n < 0 || (size_t)n >= sizeof(w->body) - used) return false;
        used += (size_t)n;
    } else {
        n = snprintf(w->body + used, sizeof(w->body) - used,
            ",\"input_connection\":{\"connection_id\":\"%s\",\"source_id\":\"%s\"}",
            c->input_connection.value.connection_id, c->input_connection.value.source_id);
        if (n < 0 || (size_t)n >= sizeof(w->body) - used) return false;
        used += (size_t)n;
    }
    if (c->max_duration_seconds.has_value) {
        n = snprintf(w->body + used, sizeof(w->body) - used, ",\"max_duration_seconds\":%" PRId64,
            c->max_duration_seconds.value);
        if (n < 0 || (size_t)n >= sizeof(w->body) - used) return false;
        used += (size_t)n;
    }
    if (c->result_profile.has_value) {
        n = snprintf(w->body + used, sizeof(w->body) - used, ",\"result_profile\":\"rtc.transcription.v1\"");
        if (n < 0 || (size_t)n >= sizeof(w->body) - used) return false;
        used += (size_t)n;
    }
    if (c->summary_profile.has_value) {
        n = snprintf(w->body + used, sizeof(w->body) - used, ",\"summary_profile\":\"summary.v1\"");
        if (n < 0 || (size_t)n >= sizeof(w->body) - used) return false;
        used += (size_t)n;
    }
    n = snprintf(w->body + used, sizeof(w->body) - used, "}");
    if (n < 0 || (size_t)n >= sizeof(w->body) - used) return false;
    *length = used + (size_t)n;
    return true;
}
static onesay_err_t execute(onesay_esp32_control_context_t *control, const uint8_t *bearer,
    size_t bearer_length, agent_operation_t operation, const void *input,
    onesay_rtc_agent_execution_resource_t *output) {
    if (!output) return ONESAY_ERR_INVALID_ARG;
    onesay_json_secure_zero(output, sizeof(*output));
    if (!control || !control->initialized || atomic_load(&control->busy) || !input ||
        !bearer || !bearer_length || bearer_length > ONESAY_CONTROL_ACCESS_TOKEN_BYTES) return ONESAY_ERR_INVALID_ARG;
    /* Heap-owned bounded snapshot and parser tokens, no large SDK stack frame.
     * Snapshot all action inputs before any key/HTTP callback can mutate them. */
    agent_workspace_t *w = calloc(1, sizeof(*w));
    if (!w) return ONESAY_ERR_NO_MEMORY;
    w->operation = operation;
    size_t body_length = 0;
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    if (operation == AGENT_CREATE) {
        memcpy(&w->create, input, sizeof(w->create));
        if (!validate_create(&w->create)) goto done;
        memcpy(w->target.room_id, w->create.room_id, sizeof(w->target.room_id));
        if (!create_body(w, &body_length)) { result = ONESAY_ERR_BUFFER_OVERFLOW; goto done; }
    } else {
        if (operation == AGENT_GET) {
            const onesay_action_agent_execution_read_input_t *read = input;
            memcpy(w->target.room_id, read->room_id, sizeof(w->target.room_id));
            memcpy(w->target.agent_execution_id, read->agent_execution_id, sizeof(w->target.agent_execution_id));
        } else {
            const onesay_action_agent_execution_stop_input_t *stop = input;
            memcpy(w->target.room_id, stop->room_id, sizeof(w->target.room_id));
            memcpy(w->target.agent_execution_id, stop->agent_execution_id, sizeof(w->target.agent_execution_id));
        }
        if (!owned_id(w->target.room_id, sizeof(w->target.room_id), "room_") ||
            !owned_id(w->target.agent_execution_id, sizeof(w->target.agent_execution_id), "aexec_")) goto done;
        if (operation == AGENT_STOP) { memcpy(w->body, "{}", 3); body_length = 2; }
    }
    const onesay_control_target_t target = {.name = "room_id", .name_length = 7,
        .id = w->target.room_id, .id_length = strlen(w->target.room_id)};
    const onesay_control_target_t secondary = {.name = "agent_execution_id", .name_length = 18,
        .id = w->target.agent_execution_id, .id_length = strlen(w->target.agent_execution_id)};
    const onesay_esp32_control_request_t request = {
        .operation_id = operation == AGENT_CREATE ? "createAgentExecution" :
            operation == AGENT_GET ? "getAgentExecution" : "stopAgentExecution",
        .target = &target, .secondary_target = operation == AGENT_CREATE ? NULL : &secondary,
        .bearer = bearer, .bearer_length = bearer_length,
        .body = operation == AGENT_GET ? NULL : w->body, .body_length = body_length};
    result = onesay_esp32_control_request(control, &request, agent_response, w);
    if (result == ONESAY_OK) memcpy(output, &w->result, sizeof(*output));
done:
    onesay_json_secure_zero(w, sizeof(*w));
    free(w);
    return result;
}
onesay_err_t onesay_esp32_agent_execution_create(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length, const onesay_action_agent_execution_create_input_t *input,
    onesay_rtc_agent_execution_resource_t *output) {
    return execute(control, bearer, bearer_length, AGENT_CREATE, input, output);
}
onesay_err_t onesay_esp32_agent_execution_get(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length, const onesay_action_agent_execution_read_input_t *input,
    onesay_rtc_agent_execution_resource_t *output) {
    return execute(control, bearer, bearer_length, AGENT_GET, input, output);
}
onesay_err_t onesay_esp32_agent_execution_stop(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length, const onesay_action_agent_execution_stop_input_t *input,
    onesay_rtc_agent_execution_resource_t *output) {
    return execute(control, bearer, bearer_length, AGENT_STOP, input, output);
}
