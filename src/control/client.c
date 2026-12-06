#include "internal.h"
#include "../protocol/json.h"
#include <limits.h>
#include <stdio.h>

static size_t bounded_length(const char *value, size_t capacity) {
    if (value == NULL) return capacity;
    size_t length = 0U;
    while (length < capacity && value[length] != '\0') length++;
    return length;
}

static bool resource_id(const char *value, const char *prefix) {
    return bounded_length(value, ONESAY_MAX_RESOURCE_ID_BYTES) < ONESAY_MAX_RESOURCE_ID_BYTES &&
        onesay_json_valid_resource_id(value, prefix);
}

static bool opaque_value(const uint8_t *value, size_t length, size_t minimum, size_t maximum) {
    if (value == NULL || length < minimum || length > maximum) return false;
    for (size_t index = 0U; index < length; index++) {
        const uint8_t c = value[index];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    }
    return true;
}

static bool enter(onesay_esp32_control_context_t *context) {
    bool expected = false;
    if (context == NULL || !context->initialized ||
        !atomic_compare_exchange_strong(&context->busy, &expected, true)) return false;
    onesay_json_secure_zero(&context->workspace, sizeof(context->workspace));
    memset(&context->last_error, 0, sizeof(context->last_error));
    context->last_retry_after_ms = 0U;
    return true;
}

static onesay_err_t leave(onesay_esp32_control_context_t *context, onesay_err_t result) {
    onesay_json_secure_zero(&context->workspace, sizeof(context->workspace));
    atomic_store(&context->busy, false);
    return result;
}

onesay_err_t onesay_esp32_control_init(onesay_esp32_control_context_t *context,
    const onesay_esp32_control_config_t *config) {
    if (context == NULL || config == NULL ||
        (config->environment != ONESAY_ENVIRONMENT_CUSTOM && config->environment != ONESAY_ENVIRONMENT_PRODUCTION) ||
        (config->environment == ONESAY_ENVIRONMENT_CUSTOM && !onesay_custom_endpoints_set()) ||
        !resource_id(config->device_id, "dev_") || !resource_id(config->project_id, "prj_") ||
        !resource_id(config->environment_id, "penv_") || !resource_id(config->application_id, "app_") ||
        config->next_idempotency_key == NULL || config->request_timeout_ms == 0U || config->request_timeout_ms > INT_MAX ||
        (config->server_certificate == NULL && config->certificate_bundle_attach == NULL) ||
        (config->server_certificate != NULL && config->certificate_bundle_attach != NULL) ||
        (config->server_certificate == NULL && config->server_certificate_length != 0U) ||
        (config->server_certificate != NULL && config->server_certificate_length == 0U)) return ONESAY_ERR_INVALID_ARG;
    const onesay_esp32_control_config_t copied = *config;
    memset(context, 0, sizeof(*context));
    context->config = copied;
    atomic_init(&context->busy, false);
    context->initialized = true;
    return ONESAY_OK;
}

onesay_err_t onesay_esp32_control_deinit(onesay_esp32_control_context_t *context) {
    if (context == NULL || !context->initialized || atomic_load(&context->busy)) return ONESAY_ERR_INVALID_ARG;
    onesay_json_secure_zero(context, sizeof(*context));
    return ONESAY_OK;
}

onesay_err_t onesay_esp32_control_request(onesay_esp32_control_context_t *context,
    const onesay_esp32_control_request_t *request, onesay_esp32_control_response_fn response, void *response_context) {
    if (request == NULL || response == NULL) return ONESAY_ERR_INVALID_ARG;
    const onesay_esp32_control_request_t copied = *request;
    onesay_control_target_t target, secondary_target;
    if (copied.target != NULL) target = *copied.target;
    if (copied.secondary_target != NULL) secondary_target = *copied.secondary_target;
    if (!enter(context)) return ONESAY_ERR_INVALID_ARG;
    onesay_err_t result = onesay_control_execute(context, copied.operation_id, copied.bearer, copied.bearer_length,
        copied.body, copied.body_length, copied.delegation_id, copied.delegation_id_length,
        copied.target == NULL ? NULL : &target, copied.secondary_target == NULL ? NULL : &secondary_target);
    if (result == ONESAY_OK) result = response(response_context, context->workspace.response, context->workspace.response_length);
    return leave(context, result);
}

onesay_esp32_control_error_t onesay_esp32_control_last_error(const onesay_esp32_control_context_t *context) {
    onesay_esp32_control_error_t result = {0};
    if (context != NULL && context->initialized && !atomic_load(&context->busy)) result = context->last_error;
    return result;
}

/* The same not-busy read as last_error. */
uint32_t onesay_esp32_control_last_retry_after_ms(const onesay_esp32_control_context_t *context) {
    uint32_t result = 0U;
    if (context != NULL && context->initialized && !atomic_load(&context->busy)) result = context->last_retry_after_ms;
    return result;
}

onesay_err_t onesay_esp32_control_set_binding(onesay_esp32_control_context_t *context,
    const char *source_id, const char *room_id) {
    if (!resource_id(source_id, "src_") || !resource_id(room_id, "room_") || !enter(context)) return ONESAY_ERR_INVALID_ARG;
    memmove(context->source_id, source_id, strlen(source_id) + 1U);
    memmove(context->room_id, room_id, strlen(room_id) + 1U);
    return leave(context, ONESAY_OK);
}

static onesay_err_t exchange_token(onesay_esp32_control_context_t *context, const uint8_t *secret, size_t length) {
    if (!opaque_value(secret, length, ONESAY_CONTROL_DEVICE_SECRET_MIN_LENGTH, ONESAY_MAX_DEVICE_SECRET_BYTES)) return ONESAY_ERR_AUTH;
    onesay_err_t result = onesay_control_execute(context, "exchangeDeviceAccessToken", secret, length, "{}", 2U, NULL, 0U, NULL, NULL);
    if (result == ONESAY_OK) result = onesay_control_decode_token(context->workspace.response,
        context->workspace.response_length, &context->workspace.token);
    return result;
}

void onesay_esp32_control_clear_credential(onesay_esp32_device_credential_t *credential) {
    if (credential != NULL) onesay_json_secure_zero(credential, sizeof(*credential));
}

/* Reuse strict UTF-8 decoding; escape JSON metacharacters and control bytes.
 * A maximum-length input needs at most 6*512 bytes plus the envelope. */
static onesay_err_t provisioning_body(onesay_esp32_control_context_t *context,
    const uint8_t *code, size_t length, size_t *body_length) {
    static const char prefix[] = "{\"provisioning_code\":\"";
    static const char hex[] = "0123456789abcdef";
    size_t cursor = 0U, count = 0U, used = sizeof(prefix) - 1U;
    char *body = context->workspace.body;
    if (code == NULL || length < ONESAY_CONTROL_PROVISIONING_CODE_MIN_LENGTH ||
        length > 4U * ONESAY_CONTROL_PROVISIONING_CODE_MAX_LENGTH) return ONESAY_ERR_INVALID_ARG;
    memcpy(body, prefix, used);
    while (cursor < length) {
        const uint8_t c = code[cursor];
        if (++count > ONESAY_CONTROL_PROVISIONING_CODE_MAX_LENGTH || used + 7U >= sizeof(context->workspace.body)) return ONESAY_ERR_INVALID_ARG;
        if (c < 0x20U) {
            body[used++] = '\\'; body[used++] = 'u'; body[used++] = '0'; body[used++] = '0';
            body[used++] = hex[c >> 4U]; body[used++] = hex[c & 15U]; cursor++;
        } else if (c == '"' || c == '\\') {
            body[used++] = '\\'; body[used++] = (char)c; cursor++;
        } else {
            size_t consumed = 0U;
            if (!onesay_json_append_raw_utf8((const char *)code + cursor, length - cursor, &consumed,
                body, sizeof(context->workspace.body), &used)) return ONESAY_ERR_INVALID_ARG;
            cursor += consumed;
        }
    }
    if (count < ONESAY_CONTROL_PROVISIONING_CODE_MIN_LENGTH) return ONESAY_ERR_INVALID_ARG;
    body[used++] = '"'; body[used++] = '}'; body[used] = '\0'; *body_length = used;
    return ONESAY_OK;
}

onesay_err_t onesay_esp32_control_exchange_provisioning(onesay_esp32_control_context_t *context,
    const uint8_t *code, size_t code_length, onesay_esp32_device_credential_t *output) {
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    onesay_esp32_control_clear_credential(output);
    if (!enter(context)) return ONESAY_ERR_INVALID_ARG;
    size_t body_length = 0U;
    onesay_err_t result = provisioning_body(context, code, code_length, &body_length);
    if (result == ONESAY_OK) result = onesay_control_execute(context, "exchangeDeviceProvisioningCode",
        NULL, 0U, context->workspace.body, body_length, NULL, 0U, NULL, NULL);
    if (result == ONESAY_OK) result = onesay_control_decode_provisioning(context->workspace.response,
        context->workspace.response_length, &context->config, output);
    if (result != ONESAY_OK) onesay_esp32_control_clear_credential(output);
    return leave(context, result);
}

static onesay_err_t authorized(onesay_esp32_control_context_t *context, const char *operation, const char *body, size_t length,
    const onesay_control_target_t *target) {
    return onesay_control_execute(context, operation, (const uint8_t *)context->workspace.token.access_token,
        strlen(context->workspace.token.access_token), body, length, NULL, 0U, target, NULL);
}

onesay_err_t onesay_esp32_control_publish_capabilities(onesay_esp32_control_context_t *context,
    const uint8_t *secret, size_t secret_length, bool audio_input) {
    static const char audio[] = "{\"protocol_version\":\"5\",\"registry_digest\":\"" ONESAY_SPEC_SHA256 "\",\"capabilities\":[{\"id\":\"audio.input\",\"state\":\"present\",\"signal_profiles\":[\"audio.pcm_s16le.v1\"]}]}";
    static const char empty[] = "{\"protocol_version\":\"5\",\"registry_digest\":\"" ONESAY_SPEC_SHA256 "\",\"capabilities\":[]}";
    const char *report = audio_input ? audio : empty;
    if (!enter(context)) return ONESAY_ERR_INVALID_ARG;
    onesay_err_t result = exchange_token(context, secret, secret_length);
    const onesay_control_target_t target = {"device_id", 9U, context->config.device_id, strlen(context->config.device_id)};
    if (result == ONESAY_OK) result = authorized(context, "publishDeviceCapabilities", report, strlen(report), &target);
    if (result == ONESAY_OK) result = onesay_control_decode_capabilities(context->workspace.response,
        context->workspace.response_length, &context->config, audio_input);
    return leave(context, result);
}


static onesay_err_t copy_ticket(onesay_esp32_control_context_t *context, char *ticket, size_t capacity, size_t *length) {
    onesay_control_connection_t connection;
    onesay_err_t result = onesay_control_decode_connection(context->workspace.response,
        context->workspace.response_length, context->config.environment, &connection);
    if (result == ONESAY_OK) {
        const size_t bytes = strlen(connection.ticket);
        if (bytes >= capacity) result = ONESAY_ERR_BUFFER_OVERFLOW;
        else { memcpy(ticket, connection.ticket, bytes + 1U); *length = bytes; }
    }
    onesay_json_secure_zero(&connection, sizeof(connection));
    return result;
}

static onesay_err_t bootstrap(void *opaque, onesay_environment_t environment, const uint8_t *secret, size_t secret_length,
    onesay_dictation_binding_t *binding, char *ticket, size_t capacity, size_t *length) {
    onesay_esp32_control_context_t *context = opaque;
    if (binding == NULL || ticket == NULL || length == NULL || capacity == 0U) return ONESAY_ERR_INVALID_ARG;
    memset(binding, 0, sizeof(*binding)); onesay_json_secure_zero(ticket, capacity); *length = 0U;
    if (!enter(context)) return ONESAY_ERR_INVALID_ARG;
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    if (environment != context->config.environment || !resource_id(context->source_id, "src_") || !resource_id(context->room_id, "room_")) goto done;
    result = exchange_token(context, secret, secret_length);
    if (result != ONESAY_OK) goto done;
    const int written = snprintf(context->workspace.body, sizeof(context->workspace.body),
        "{\"room_id\":\"%s\",\"protocol_version\":\"1\",\"requested_grants\":[\"livekit.room_join\",\"source.use\",\"livekit.publish:microphone\",\"task.dictation.create\",\"task.cancel\",\"artifact.subscribe\"]}", context->room_id);
    if (written < 0 || (size_t)written >= sizeof(context->workspace.body)) { result = ONESAY_ERR_BUFFER_OVERFLOW; goto done; }
    result = authorized(context, "createRealtimeConnection", context->workspace.body, (size_t)written, NULL);
    if (result == ONESAY_OK) result = copy_ticket(context, ticket, capacity, length);
    if (result == ONESAY_OK) {
        memcpy(binding->source_id, context->source_id, sizeof(binding->source_id));
        memcpy(binding->room_id, context->room_id, sizeof(binding->room_id));
    }
done:
    return leave(context, result);
}

static onesay_err_t resume(void *opaque, onesay_environment_t environment, const uint8_t *secret, size_t secret_length,
    const onesay_dictation_binding_t *binding, const char *resume_token, size_t resume_length,
    char *ticket, size_t capacity, size_t *length) {
    onesay_esp32_control_context_t *context = opaque;
    if (ticket == NULL || length == NULL || capacity == 0U) return ONESAY_ERR_INVALID_ARG;
    onesay_json_secure_zero(ticket, capacity); *length = 0U;
    if (!enter(context)) return ONESAY_ERR_INVALID_ARG;
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    if (environment != context->config.environment || binding == NULL ||
        !resource_id(binding->source_id, "src_") || !resource_id(binding->room_id, "room_") ||
        strcmp(binding->source_id, context->source_id) != 0 || strcmp(binding->room_id, context->room_id) != 0 ||
        !opaque_value((const uint8_t *)resume_token, resume_length, 24U, ONESAY_MAX_RESUME_TOKEN_BYTES - 1U) ||
        memcmp(resume_token, "rsm_", 4U) != 0) goto done;
    result = exchange_token(context, secret, secret_length);
    if (result != ONESAY_OK) goto done;
    const int written = snprintf(context->workspace.body, sizeof(context->workspace.body),
        "{\"resume_token\":\"%.*s\",\"protocol_version\":\"1\"}", (int)resume_length, resume_token);
    if (written < 0 || (size_t)written >= sizeof(context->workspace.body)) { result = ONESAY_ERR_BUFFER_OVERFLOW; goto done; }
    result = authorized(context, "resumeRealtimeConnection", context->workspace.body, (size_t)written, NULL);
    if (result == ONESAY_OK) result = copy_ticket(context, ticket, capacity, length);
done:
    return leave(context, result);
}

onesay_control_plane_t onesay_esp32_control_plane(onesay_esp32_control_context_t *context) {
    onesay_control_plane_t result = {0};
    if (context != NULL && context->initialized) {
        result.context = context; result.exchange_and_prepare = bootstrap; result.exchange_resume = resume;
    }
    return result;
}
