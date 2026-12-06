#include "native.h"
#include "selection.h"
#include "../protocol/json.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static onesay_err_t admission_response(void *opaque, const char *body, size_t length) {
    onesay_esp32_rtc_t *session = opaque;
    /* Decoder clears output first: expected scope must use an independent copy. */
    char room[32], app_session[35];
    memcpy(room, session->admission.room_id, sizeof(room));
    memcpy(app_session, session->admission.app_session_id, sizeof(app_session));
    const onesay_err_t result = onesay_rtc_decode_admission(body, length,
        room, app_session, &session->admission);
    onesay_json_secure_zero(room, sizeof(room));
    onesay_json_secure_zero(app_session, sizeof(app_session));
    return result;
}

/* The ESP32 has no frame-encryption profile. The contract accepts only "e2ee"
 * and an absent field selects transport-only "none", so any selected value
 * (including "none") is refused before allocation or any request instead of
 * being dropped or silently aliased to "none". */
static bool transport_only(const onesay_action_rtc_connection_create_input_t *input) {
    return !input->media_encryption.has_value;
}

onesay_err_t onesay_esp32_rtc_prepare(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length,
    const onesay_action_rtc_connection_create_input_t *input,
    const char *delegation_id,
    onesay_esp32_rtc_t **output) {
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    *output = NULL;
    char selection[31];
    if (!onesay_rtc_copy_delegation(delegation_id, selection)) return ONESAY_ERR_INVALID_ARG;
    if (control == NULL || !control->initialized || input == NULL || bearer == NULL ||
        bearer_length == 0U || bearer_length > ONESAY_CONTROL_ACCESS_TOKEN_BYTES ||
        memchr(input->room_id, '\0', sizeof(input->room_id)) == NULL ||
        memchr(input->app_session_id, '\0', sizeof(input->app_session_id)) == NULL ||
        !onesay_json_valid_resource_id(input->room_id, "room_") ||
        !onesay_json_valid_resource_id(input->app_session_id, "appsess_") ||
        !transport_only(input)) return ONESAY_ERR_INVALID_ARG;
    onesay_esp32_rtc_t *session = calloc(1U, sizeof(*session));
    if (session == NULL) return ONESAY_ERR_NO_MEMORY;
    atomic_init(&session->state, ONESAY_RTC_PREPARED);
    atomic_init(&session->closed, false);
    memcpy(session->admission.room_id, input->room_id, sizeof(input->room_id));
    memcpy(session->admission.app_session_id, input->app_session_id, sizeof(input->app_session_id));
    char body[128] = {0};
    const int written = snprintf(body, sizeof(body),
        "{\"room_id\":\"%s\",\"app_session_id\":\"%s\"}",
        session->admission.room_id, session->admission.app_session_id);
    onesay_err_t result = ONESAY_ERR_BUFFER_OVERFLOW;
    if (written > 0 && (size_t)written < sizeof(body)) {
        const onesay_esp32_control_request_t request = {
            .operation_id = "createRTCConnection", .bearer = bearer,
            .delegation_id = selection[0] ? selection : NULL,
            .delegation_id_length = selection[0] ? 30U : 0U,
            .bearer_length = bearer_length, .body = body, .body_length = (size_t)written
        };
        result = onesay_esp32_control_request(control, &request, admission_response, session);
    }
    onesay_json_secure_zero(body, sizeof(body));
    if (result != ONESAY_OK) {
        onesay_rtc_clear_admission(&session->admission);
        onesay_json_secure_zero(session, sizeof(*session));
        free(session);
        return result;
    }
    *output = session;
    return ONESAY_OK;
}

onesay_err_t onesay_esp32_rtc_read_binding(const onesay_esp32_rtc_t *session,
    onesay_rtc_binding_t *output) {
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    memset(output, 0, sizeof(*output));
    if (session == NULL) return ONESAY_ERR_INVALID_ARG;
    memcpy(output->connection_id, session->admission.connection_id, sizeof(output->connection_id));
    memcpy(output->room_id, session->admission.room_id, sizeof(output->room_id));
    memcpy(output->participant_id, session->admission.participant_id, sizeof(output->participant_id));
    memcpy(output->app_session_id, session->admission.app_session_id, sizeof(output->app_session_id));
    output->connection_generation = (uint64_t)session->admission.connection_generation;
    memcpy(output->expires_at, session->admission.expires_at, sizeof(output->expires_at));
    output->state = atomic_load(&session->closed) ? ONESAY_RTC_CLOSED :
        (onesay_rtc_state_t)atomic_load(&session->state);
    return ONESAY_OK;
}

typedef struct {
    onesay_esp32_rtc_t *session;
    const char *source_id;
    uint64_t now;
} start_response_t;

static onesay_err_t start_response(void *opaque, const char *body, size_t length) {
    start_response_t *response = opaque;
    return onesay_rtc_decode_started_call(body, length, response->source_id, response->now,
        &response->session->admission, &response->session->publication);
}

static bool owned_text(const char *value, size_t capacity) {
    return memchr(value, '\0', capacity) != NULL;
}

/* agent_profile follows the contract's ^[a-z][a-z0-9._-]{0,63}$; nothing outside it reaches the JSON body. */
static bool agent_profile(const char *value, size_t capacity) {
    if (!owned_text(value, capacity) || value[0] < 'a' || value[0] > 'z') return false;
    for (size_t index = 1U; value[index] != '\0'; index++) {
        const char c = value[index];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')) return false;
    }
    return true;
}

onesay_err_t onesay_esp32_device_agent_call_start(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length,
    const onesay_action_device_agent_call_start_input_t *input, uint64_t now_unix_ms,
    onesay_esp32_rtc_t **output) {
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    *output = NULL;
    if (control == NULL || !control->initialized || input == NULL || bearer == NULL ||
        bearer_length == 0U || bearer_length > ONESAY_CONTROL_ACCESS_TOKEN_BYTES || now_unix_ms == 0U ||
        !owned_text(input->device_id, sizeof(input->device_id)) ||
        !onesay_json_valid_resource_id(input->device_id, "dev_") ||
        !owned_text(input->environment_id, sizeof(input->environment_id)) ||
        !onesay_json_valid_resource_id(input->environment_id, "penv_") ||
        (input->source_id.has_value &&
            (!owned_text(input->source_id.value, sizeof(input->source_id.value)) ||
             !onesay_json_valid_resource_id(input->source_id.value, "src_"))) ||
        !agent_profile(input->agent_profile, sizeof(input->agent_profile)) ||
        /* The bearer is the context's own Device token: the path can name only that Device and its Environment. */
        strcmp(input->device_id, control->config.device_id) != 0 ||
        strcmp(input->environment_id, control->config.environment_id) != 0) return ONESAY_ERR_INVALID_ARG;
    onesay_esp32_rtc_t *session = calloc(1U, sizeof(*session));
    if (session == NULL) return ONESAY_ERR_NO_MEMORY;
    atomic_init(&session->state, ONESAY_RTC_PREPARED);
    atomic_init(&session->closed, false);
    /* Independent copies: Control callbacks cannot retarget the path, Source or body through caller storage. */
    /* Fixed text 35 + agent_profile up to 64 + source_id 30 = 129 characters: 160 holds the longest the contract allows. */
    char device[31], source[31] = {0}, body[160] = {0};
    memcpy(device, input->device_id, sizeof(device));
    int written = 0;
    if (input->source_id.has_value) {
        memcpy(source, input->source_id.value, sizeof(source));
        written = snprintf(body, sizeof(body), "{\"agent_profile\":\"%s\",\"source_id\":\"%s\"}",
            input->agent_profile, source);
    } else {
        written = snprintf(body, sizeof(body), "{\"agent_profile\":\"%s\"}", input->agent_profile);
    }
    onesay_err_t result = ONESAY_ERR_BUFFER_OVERFLOW;
    if (written > 0 && (size_t)written < sizeof(body)) {
        const onesay_control_target_t target = {.name = "device_id", .name_length = 9U,
            .id = device, .id_length = strlen(device)};
        const onesay_esp32_control_request_t request = {
            .operation_id = "startDeviceAgentCall", .target = &target, .bearer = bearer,
            .bearer_length = bearer_length, .body = body, .body_length = (size_t)written
        };
        start_response_t response = {.session = session, .source_id = input->source_id.has_value ? source : NULL, .now = now_unix_ms};
        result = onesay_esp32_control_request(control, &request, start_response, &response);
    }
    onesay_json_secure_zero(body, sizeof(body));
    onesay_json_secure_zero(device, sizeof(device));
    onesay_json_secure_zero(source, sizeof(source));
    if (result != ONESAY_OK) {
        onesay_rtc_clear_admission(&session->admission);
        onesay_rtc_clear_publication(&session->publication);
        onesay_json_secure_zero(session, sizeof(*session));
        free(session);
        return result;
    }
    /* The publication is already admitted: onesay_esp32_rtc_connect_audio (which would mint one) refuses this session. */
    session->publication_attempted = true;
    session->started_call = true;
    *output = session;
    return ONESAY_OK;
}

/* GetDeviceAgentCall's answer, decoded exactly (the getDeviceAgentCall schema). The call and
 * Room ids are validated and dropped; only the closed state and end_reason leave the decoder. */
static bool call_fields(const onesay_json_document_t *d, int object, const char *const *fields, size_t count) {
    if (object < 0 || d->tokens[object].type != JSMN_OBJECT ||
        !onesay_json_object_has_only_fields(d, object, fields, count)) return false;
    for (size_t index = 0U; index < count; index++)
        if (onesay_json_field_index(d, object, fields[index]) < 0) return false;
    return true;
}

static bool call_state(const char *value, onesay_device_agent_call_state_t *state) {
    static const char *const names[] = {"starting", "ready", "executing", "ended"};
    static const onesay_device_agent_call_state_t states[] = {ONESAY_DEVICE_AGENT_CALL_STARTING, ONESAY_DEVICE_AGENT_CALL_READY,
        ONESAY_DEVICE_AGENT_CALL_EXECUTING, ONESAY_DEVICE_AGENT_CALL_ENDED};
    for (size_t index = 0U; index < sizeof(names) / sizeof(names[0]); index++)
        if (strcmp(value, names[index]) == 0) { *state = states[index]; return true; }
    return false;
}

static bool call_end_reason(const char *value, onesay_device_agent_call_end_reason_t *reason) {
    static const char *const names[] = {"budget_exceeded", "quota_exceeded", "delegation_revoked", "delegation_required",
        "grant_missing", "horizon", "ended", "not_joined"};
    static const onesay_device_agent_call_end_reason_t reasons[] = {ONESAY_DEVICE_AGENT_CALL_END_REASON_BUDGET_EXCEEDED,
        ONESAY_DEVICE_AGENT_CALL_END_REASON_QUOTA_EXCEEDED, ONESAY_DEVICE_AGENT_CALL_END_REASON_DELEGATION_REVOKED,
        ONESAY_DEVICE_AGENT_CALL_END_REASON_DELEGATION_REQUIRED, ONESAY_DEVICE_AGENT_CALL_END_REASON_GRANT_MISSING,
        ONESAY_DEVICE_AGENT_CALL_END_REASON_HORIZON, ONESAY_DEVICE_AGENT_CALL_END_REASON_ENDED,
        ONESAY_DEVICE_AGENT_CALL_END_REASON_NOT_JOINED};
    for (size_t index = 0U; index < sizeof(names) / sizeof(names[0]); index++)
        if (strcmp(value, names[index]) == 0) { *reason = reasons[index]; return true; }
    return false;
}

static onesay_err_t call_response(void *opaque, const char *body, size_t length) {
    static const char *const envelope[] = {"data"};
    static const char *const item_fields[] = {"id", "state", "room_id", "end_reason"};
    onesay_device_agent_call_t *output = opaque;
    memset(output, 0, sizeof(*output));
    /* {"data":[{four fields}]} is 11 tokens; 24 leaves room for nothing else to pass. */
    jsmntok_t tokens[24];
    onesay_json_document_t d = {0};
    char id[33] = {0}, room[32] = {0}, state[16] = {0}, reason[24] = {0};
    size_t copied = 0U;
    onesay_device_agent_call_t decoded = {0};
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    if (!onesay_json_parse_document(body, length, ONESAY_CONTROL_RESPONSE_BYTES, &d, tokens, sizeof(tokens) / sizeof(tokens[0])) ||
        !call_fields(&d, 0, envelope, 1U)) goto done;
    const int data = onesay_json_field_index(&d, 0, "data");
    if (data < 0 || d.tokens[data].type != JSMN_ARRAY) goto done;
    if (d.tokens[data].size == 0) { result = ONESAY_OK; goto done; }
    if (d.tokens[data].size != 1) goto done;
    int item = -1;
    for (int index = data + 1; index < d.count; index++)
        if (d.tokens[index].parent == data) { item = index; break; }
    const int reason_index = item < 0 ? -2 : onesay_json_field_index(&d, item, "end_reason");
    if (reason_index == -2 || !call_fields(&d, item, item_fields, reason_index >= 0 ? 4U : 3U) ||
        !onesay_json_copy_small_string_field(&d, item, "id", id, sizeof(id), &copied) ||
        !onesay_json_valid_resource_id(id, "dcall_") ||
        !onesay_json_copy_small_string_field(&d, item, "room_id", room, sizeof(room), &copied) ||
        !onesay_json_valid_resource_id(room, "room_") ||
        !onesay_json_copy_small_string_field(&d, item, "state", state, sizeof(state), &copied) ||
        !call_state(state, &decoded.state)) goto done;
    if (reason_index >= 0 && (decoded.state != ONESAY_DEVICE_AGENT_CALL_ENDED ||
        !onesay_json_copy_small_string_field(&d, item, "end_reason", reason, sizeof(reason), &copied) ||
        !call_end_reason(reason, &decoded.end_reason))) goto done;
    *output = decoded;
    result = ONESAY_OK;
done:
    onesay_json_secure_zero(id, sizeof(id));
    onesay_json_secure_zero(room, sizeof(room));
    onesay_json_secure_zero(tokens, sizeof(tokens));
    onesay_json_secure_zero(&d, sizeof(d));
    if (result != ONESAY_OK) memset(output, 0, sizeof(*output));
    return result;
}

onesay_err_t onesay_esp32_device_agent_call_read(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length, const char *device_id, onesay_device_agent_call_t *output) {
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    memset(output, 0, sizeof(*output));
    /* Bounded scan: device_id may be shorter than the 31-byte id buffer. */
    size_t device_length = 0U;
    if (device_id != NULL) while (device_length < 31U && device_id[device_length] != '\0') device_length++;
    if (control == NULL || !control->initialized || bearer == NULL ||
        bearer_length == 0U || bearer_length > ONESAY_CONTROL_ACCESS_TOKEN_BYTES ||
        device_id == NULL || device_length != 30U || !onesay_json_valid_resource_id(device_id, "dev_") ||
        /* The bearer is the context's own Device token: the path can name only that Device. */
        strcmp(device_id, control->config.device_id) != 0) return ONESAY_ERR_INVALID_ARG;
    char device[31];
    memcpy(device, device_id, sizeof(device));
    const onesay_control_target_t target = {.name = "device_id", .name_length = 9U, .id = device, .id_length = 30U};
    const onesay_esp32_control_request_t request = {
        .operation_id = "getDeviceAgentCall", .target = &target, .bearer = bearer, .bearer_length = bearer_length
    };
    onesay_device_agent_call_t decoded = {0};
    const onesay_err_t result = onesay_esp32_control_request(control, &request, call_response, &decoded);
    onesay_json_secure_zero(device, sizeof(device));
    if (result == ONESAY_OK) *output = decoded;
    return result;
}
