#include "response.h"
#include "onesay_application_session_contract.h"
#define ONESAY_JSON_TOKEN_LIMIT ONESAY_CONTROL_JSON_TOKENS
#define ONESAY_JSON_DEPTH_LIMIT ONESAY_CONTROL_JSON_DEPTH
#include "../protocol/json.h"

static bool base64url_character(char value) {
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
        (value >= '0' && value <= '9') || value == '-' || value == '_';
}

/* Select only the compact-token shape; signature/claims authority stays server-side. */
static bool compact_token(const char *value, size_t length) {
    size_t index, segment_length = 0U;
    unsigned int separators = 0U;
    for (index = 0U; index < length; index++) {
        if (value[index] == '.') {
            if (segment_length == 0U || ++separators > 2U) return false;
            segment_length = 0U;
        } else {
            if (!base64url_character(value[index])) return false;
            segment_length++;
        }
    }
    return separators == 2U && segment_length > 0U;
}

static int response_data(const char *message, size_t length, onesay_json_document_t *document, jsmntok_t *tokens) {
    static const char *const fields[] = {"data"};
    int data;
    if (!onesay_json_parse_document(message, length, ONESAY_CONTROL_RESPONSE_BYTES, document, tokens, ONESAY_JSON_TOKEN_LIMIT) ||
        !onesay_json_object_has_only_fields(document, 0, fields, 1U)) return -1;
    data = onesay_json_field_index(document, 0, "data");
    return data >= 0 && document->tokens[data].type == JSMN_OBJECT ? data : -1;
}

onesay_err_t onesay_control_decode_token(const char *message, size_t length, onesay_control_token_t *output) {
    static const char *const fields[] = {"access_token", "token_type", "expires_at"};
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    char token_type[8] = {0};
    size_t token_length = 0U, type_length = 0U, expires_length = 0U;
    int data;
    bool valid;
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    onesay_json_secure_zero(output, sizeof(*output));
    data = response_data(message, length, &document, tokens);
    valid = data >= 0 && onesay_json_object_has_only_fields(&document, data, fields, 3U) &&
        onesay_json_copy_small_string_field(&document, data, "access_token", output->access_token, sizeof(output->access_token), &token_length) &&
        compact_token(output->access_token, token_length) &&
        onesay_json_copy_small_string_field(&document, data, "token_type", token_type, sizeof(token_type), &type_length) &&
        type_length == 6U && strcmp(token_type, "Bearer") == 0 &&
        onesay_json_copy_small_string_field(&document, data, "expires_at", output->expires_at, sizeof(output->expires_at), &expires_length) &&
        onesay_json_valid_timestamp(output->expires_at, expires_length);
    onesay_json_secure_zero(token_type, sizeof(token_type));
    onesay_json_secure_zero(&document, sizeof(document));
    onesay_json_secure_zero(tokens, sizeof(tokens));
    if (!valid) onesay_json_secure_zero(output, sizeof(*output));
    return valid ? ONESAY_OK : ONESAY_ERR_INVALID_ARG;
}

onesay_err_t onesay_control_decode_connection(const char *message, size_t length,
    onesay_environment_t environment, onesay_control_connection_t *output) {
    static const char *const fields[] = {"connection_id", "websocket_url", "expires_at", "protocol_version"};
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    char url[ONESAY_MAX_TICKET_BYTES + 128U] = {0};
    char protocol[4] = {0};
    const char *prefix;
    size_t url_length = 0U, id_length = 0U, expires_length = 0U, protocol_length = 0U, prefix_length, index;
    int data;
    bool valid;
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    onesay_json_secure_zero(output, sizeof(*output));
    if (environment != ONESAY_ENVIRONMENT_CUSTOM && environment != ONESAY_ENVIRONMENT_PRODUCTION) return ONESAY_ERR_INVALID_ARG;
    prefix = environment == ONESAY_ENVIRONMENT_CUSTOM ? ONESAY_PLATFORM_REALTIME_CUSTOM "?ticket=" : ONESAY_PLATFORM_REALTIME_PRODUCTION "?ticket=";
    prefix_length = strlen(prefix);
    data = response_data(message, length, &document, tokens);
    valid = data >= 0 && onesay_json_object_has_only_fields(&document, data, fields, 4U) &&
        onesay_json_copy_small_string_field(&document, data, "connection_id", output->connection_id, sizeof(output->connection_id), &id_length) &&
        onesay_json_valid_resource_id(output->connection_id, "conn_") &&
        onesay_json_copy_small_string_field(&document, data, "protocol_version", protocol, sizeof(protocol), &protocol_length) &&
        protocol_length == 1U && strcmp(protocol, "1") == 0 &&
        onesay_json_copy_small_string_field(&document, data, "expires_at", output->expires_at, sizeof(output->expires_at), &expires_length) &&
        onesay_json_valid_timestamp(output->expires_at, expires_length) &&
        onesay_json_copy_small_string_field(&document, data, "websocket_url", url, sizeof(url), &url_length) &&
        url_length > prefix_length + 5U && url_length - prefix_length < sizeof(output->ticket) &&
        memcmp(url, prefix, prefix_length) == 0 && memcmp(url + prefix_length, "rtkt_", 5U) == 0;
    if (valid) {
        for (index = prefix_length + 5U; index < url_length; index++) {
            if (!base64url_character(url[index])) { valid = false; break; }
        }
        if (valid) memcpy(output->ticket, url + prefix_length, url_length - prefix_length + 1U);
    }
    onesay_json_secure_zero(url, sizeof(url));
    onesay_json_secure_zero(protocol, sizeof(protocol));
    onesay_json_secure_zero(&document, sizeof(document));
    onesay_json_secure_zero(tokens, sizeof(tokens));
    if (!valid) onesay_json_secure_zero(output, sizeof(*output));
    return valid ? ONESAY_OK : ONESAY_ERR_INVALID_ARG;
}

static bool scope_field(const onesay_json_document_t *document, int data, const char *field,
    const char *prefix, const char *expected) {
    char value[ONESAY_MAX_RESOURCE_ID_BYTES] = {0};
    size_t length = 0U;
    return onesay_json_copy_small_string_field(document, data, field, value, sizeof(value), &length) &&
        onesay_json_valid_resource_id(value, prefix) && strcmp(value, expected) == 0;
}

static bool bounded_text(const onesay_json_document_t *document, int index, size_t minimum, size_t maximum) {
    char value[2049] = {0};
    size_t length = 0U;
    bool valid = onesay_json_copy_json_string(document, index, value, sizeof(value), &length);
    if (valid) {
        const size_t count = onesay_json_utf8_codepoint_count(value, length);
        valid = count >= minimum && count <= maximum;
    }
    onesay_json_secure_zero(value, sizeof(value));
    return valid;
}

static bool date_field(const onesay_json_document_t *document, int object, const char *field, bool nullable) {
    const int index = onesay_json_field_index(document, object, field);
    if (index < 0) return false;
    const jsmntok_t *token = &document->tokens[index];
    if (nullable && token->type == JSMN_PRIMITIVE && token->end - token->start == 4 &&
        memcmp(document->message + token->start, "null", 4U) == 0) return true;
    char value[40] = {0}; size_t length = 0U;
    return onesay_json_copy_json_string(document, index, value, sizeof(value), &length) &&
        onesay_json_valid_timestamp(value, length);
}

static bool device_metadata(const onesay_json_document_t *document, int object) {
    if (object < 0 || document->tokens[object].type != JSMN_OBJECT || document->tokens[object].size > 32) return false;
    char key[257] = {0}, previous[257] = {0};
    bool valid = false;
    for (int index = 0; index < document->count; index++) {
        if (document->tokens[index].parent != object) continue;
        size_t length = 0U;
        if (document->tokens[index].size != 1 ||
            !onesay_json_copy_json_string(document, index, key, sizeof(key), &length) ||
            length == 0U || onesay_json_utf8_codepoint_count(key, length) > 64U) goto done;
        for (int earlier = 0; earlier < index; earlier++) {
            if (document->tokens[earlier].parent != object) continue;
            if (!onesay_json_copy_json_string(document, earlier, previous, sizeof(previous), &length) ||
                strcmp(key, previous) == 0) goto done;
        }
        int value = -1;
        for (int child = index + 1; child < document->count; child++) {
            if (document->tokens[child].parent == index) { value = child; break; }
        }
        if (!bounded_text(document, value, 0U, 512U)) goto done;
    }
    valid = true;
done:
    onesay_json_secure_zero(key, sizeof(key)); onesay_json_secure_zero(previous, sizeof(previous));
    return valid;
}

static bool credential_scopes(const onesay_json_document_t *document, int array) {
    if (array < 0 || document->tokens[array].type != JSMN_ARRAY || document->tokens[array].size > 32) return false;
    char grant[128] = {0}, previous[128] = {0};
    bool valid = false;
    for (int index = 0; index < document->count; index++) {
        if (document->tokens[index].parent != array) continue;
        size_t length = 0U;
        if (!onesay_json_copy_json_string(document, index, grant, sizeof(grant), &length) || !onesay_control_known_grant(grant)) goto done;
        for (int earlier = 0; earlier < index; earlier++) {
            if (document->tokens[earlier].parent != array) continue;
            if (!onesay_json_copy_json_string(document, earlier, previous, sizeof(previous), &length) ||
                strcmp(grant, previous) == 0) goto done;
        }
    }
    valid = true;
done:
    onesay_json_secure_zero(grant, sizeof(grant)); onesay_json_secure_zero(previous, sizeof(previous));
    return valid;
}

onesay_err_t onesay_control_decode_provisioning(const char *message, size_t length,
    const onesay_esp32_control_config_t *scope, onesay_esp32_device_credential_t *output) {
    static const char *const fields[] = {"device", "credential", "device_secret"};
    static const char *const device_fields[] = {"id", "project_id", "environment_id", "application_id", "name", "model",
        "status", "firmware_version", "sdk_version", "metadata", "created_at", "updated_at", "last_seen_at", "revoked_at"};
    static const char *const credential_fields[] = {"id", "prefix", "status", "scopes", "created_at"};
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    bool valid = false;
    size_t id_length = 0U;
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    onesay_json_secure_zero(output, sizeof(*output));
    if (scope == NULL) return ONESAY_ERR_INVALID_ARG;
    const int data = response_data(message, length, &document, tokens);
    if (data < 0 || !onesay_json_object_has_only_fields(&document, data, fields, 3U)) goto done;
    const int device = onesay_json_field_index(&document, data, "device");
    if (!onesay_json_object_has_only_fields(&document, device, device_fields, 14U) ||
        !scope_field(&document, device, "id", "dev_", scope->device_id) ||
        !scope_field(&document, device, "project_id", "prj_", scope->project_id) ||
        !scope_field(&document, device, "environment_id", "penv_", scope->environment_id) ||
        !scope_field(&document, device, "application_id", "app_", scope->application_id) ||
        !onesay_json_token_equals(&document, onesay_json_field_index(&document, device, "status"), "active") ||
        !bounded_text(&document, onesay_json_field_index(&document, device, "name"), 1U, 200U) ||
        !bounded_text(&document, onesay_json_field_index(&document, device, "model"), 1U, 200U) ||
        !bounded_text(&document, onesay_json_field_index(&document, device, "firmware_version"), 0U, 100U) ||
        !bounded_text(&document, onesay_json_field_index(&document, device, "sdk_version"), 0U, 100U) ||
        !device_metadata(&document, onesay_json_field_index(&document, device, "metadata")) ||
        !date_field(&document, device, "created_at", false) || !date_field(&document, device, "updated_at", false) ||
        !date_field(&document, device, "last_seen_at", true) || !date_field(&document, device, "revoked_at", true)) goto done;
    const int credential = onesay_json_field_index(&document, data, "credential");
    if (!onesay_json_object_has_only_fields(&document, credential, credential_fields, 5U) ||
        !onesay_json_copy_small_string_field(&document, credential, "id", output->credential_id, sizeof(output->credential_id), &id_length) ||
        !onesay_json_valid_resource_id(output->credential_id, "cred_") ||
        !bounded_text(&document, onesay_json_field_index(&document, credential, "prefix"), 8U, 64U) ||
        !onesay_json_token_equals(&document, onesay_json_field_index(&document, credential, "status"), "active") ||
        !credential_scopes(&document, onesay_json_field_index(&document, credential, "scopes")) ||
        !date_field(&document, credential, "created_at", false) ||
        !onesay_json_copy_small_string_field(&document, data, "device_secret", (char *)output->device_secret,
            sizeof(output->device_secret), &output->device_secret_length) ||
        output->device_secret_length < ONESAY_CONTROL_DEVICE_SECRET_MIN_LENGTH) goto done;
    /* Secrets are URL-safe and opaque, as consumed by the
     * token exchange. Reject values that cannot safely enter that same path. */
    for (size_t index = 0U; index < output->device_secret_length; index++) {
        if (!base64url_character((char)output->device_secret[index])) goto done;
    }
    valid = true;
done:
    onesay_json_secure_zero(&document, sizeof(document));
    onesay_json_secure_zero(tokens, sizeof(tokens));
    if (!valid) onesay_json_secure_zero(output, sizeof(*output));
    return valid ? ONESAY_OK : ONESAY_ERR_INVALID_ARG;
}

onesay_err_t onesay_control_decode_capabilities(const char *message, size_t length,
    const onesay_esp32_control_config_t *scope, bool audio_input) {
    onesay_app_contract_device_capability_envelope_t envelope;
    bool valid = false;
    memset(&envelope, 0, sizeof(envelope));
    if (scope == NULL || length > ONESAY_CONTROL_RESPONSE_BYTES ||
        !onesay_app_contract_parse_device_capability_envelope_json(message, length, &envelope, sizeof(envelope))) goto done;
    const onesay_app_contract_device_capability_resource_t *value = &envelope.data;
    if (strcmp(value->device_id, scope->device_id) != 0 || strcmp(value->project_id, scope->project_id) != 0 ||
        strcmp(value->environment_id, scope->environment_id) != 0 || strcmp(value->report.registry_digest, ONESAY_SPEC_SHA256) != 0) goto done;
    if (!audio_input) { valid = value->report.capabilities.count == 0U; goto done; }
    valid = value->report.capabilities.count == 1U &&
        strcmp(value->report.capabilities.items[0].id, "audio.input") == 0 &&
        strcmp(value->report.capabilities.items[0].state, "present") == 0 &&
        value->report.capabilities.items[0].signal_profiles.count == 1U &&
        strcmp(value->report.capabilities.items[0].signal_profiles.items[0], "audio.pcm_s16le.v1") == 0;
done:
    onesay_json_secure_zero(&envelope, sizeof(envelope));
    return valid ? ONESAY_OK : ONESAY_ERR_INVALID_ARG;
}


onesay_err_t onesay_control_decode_error(const char *message, size_t length,
    int http_status, const char *request_id, onesay_esp32_control_error_t *output) {
    static const char *const envelope_fields[] = {"error"};
    static const char *const fields[] = {"code", "message", "type", "request_id", "retryable", "details"};
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    const onesay_control_error_definition_t *definition = NULL;
    size_t code_length = 0U, id_length = 0U;
    int error, message_index, type_index, details;
    bool valid = false;
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    onesay_json_secure_zero(output, sizeof(*output));
    if (request_id == NULL || !onesay_json_parse_document(message, length, ONESAY_CONTROL_RESPONSE_BYTES, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) ||
        !onesay_json_object_has_only_fields(&document, 0, envelope_fields, 1U)) goto done;
    error = onesay_json_field_index(&document, 0, "error");
    if (!onesay_json_object_has_only_fields(&document, error, fields, 6U) ||
        !onesay_json_copy_small_string_field(&document, error, "code", output->code, sizeof(output->code), &code_length) ||
        !onesay_json_copy_small_string_field(&document, error, "request_id", output->request_id, sizeof(output->request_id), &id_length) ||
        strcmp(output->request_id, request_id) != 0 || id_length < 5U || strncmp(request_id, "req_", 4U) != 0 ||
        !onesay_json_parse_bool(&document, onesay_json_field_index(&document, error, "retryable"), &output->retryable)) goto done;
    definition = onesay_control_error_find(output->code);
    if (definition == NULL || definition->http_status != http_status || definition->retryable != output->retryable) goto done;
    message_index = onesay_json_field_index(&document, error, "message");
    type_index = onesay_json_field_index(&document, error, "type");
    details = onesay_json_field_index(&document, error, "details");
    if (message_index < 0 || document.tokens[message_index].type != JSMN_STRING ||
        type_index < 0 || document.tokens[type_index].type != JSMN_STRING ||
        (details >= 0 && document.tokens[details].type != JSMN_OBJECT)) goto done;
    output->http_status = http_status;
    valid = true;
done:
    onesay_json_secure_zero(&document, sizeof(document));
    onesay_json_secure_zero(tokens, sizeof(tokens));
    if (!valid) onesay_json_secure_zero(output, sizeof(*output));
    return valid ? ONESAY_OK : ONESAY_ERR_INVALID_ARG;
}
