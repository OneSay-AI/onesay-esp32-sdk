#include "../control/internal.h"
#include "../../third_party/native_lifecycle/onesay_native_http.h"
#include "../../third_party/native_lifecycle/onesay_native_security.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#include "onesay_http_idempotency.h"
#include "onesay_delegation_contract.h"
#include "delegation_execution.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
/* The SDK's own bounded JSON reader, with the Control limits response.c uses. */
#define ONESAY_JSON_TOKEN_LIMIT ONESAY_CONTROL_JSON_TOKENS
#define ONESAY_JSON_DEPTH_LIMIT ONESAY_CONTROL_JSON_DEPTH
#include "../protocol/json.h"

#if !defined(CONFIG_MBEDTLS_HAVE_TIME) || !CONFIG_MBEDTLS_HAVE_TIME || \
    !defined(CONFIG_MBEDTLS_HAVE_TIME_DATE) || !CONFIG_MBEDTLS_HAVE_TIME_DATE
#error "OneSay native TLS requires certificate validity-date verification and a valid host clock"
#endif
#if (defined(CONFIG_ESP_TLS_INSECURE) && CONFIG_ESP_TLS_INSECURE) || \
    (defined(CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY) && CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY)
#error "OneSay native TLS requires server certificate verification"
#endif
#if !defined(CONFIG_ESP_HTTP_CLIENT_ENABLE_HTTPS) || !CONFIG_ESP_HTTP_CLIENT_ENABLE_HTTPS
#error "OneSay Control API requires HTTPS"
#endif

static const char *const TAG = "onesay_control";

/* A transient
 * connect or TLS handshake failure, such as a silent close during the handshake (MBEDTLS_ERR_SSL_CONN_EOF, -0x7280), ended a whole
 * Control call. Neither esp_http_client nor esp-tls retries a connection (ESP-IDF v6.0.2 7101770dc6, esp_http_client.c:1689-1691
 * returns ESP_ERR_HTTP_CONNECT once), and the LiveKit ESP32 SDK's retry with backoff (client-sdk-esp32 fbf09edf27, core/engine.c
 * handle_state_backoff, core/utils.c backoff_ms_for_attempt) belongs to its signaling engine, private to that component and absent
 * when RTC is off. So the Control seam retries the connection itself: at most twice, only when open() failed with
 * ESP_ERR_HTTP_CONNECT, which esp_http_client returns before esp_http_client_request_send writes any request byte (:1872-1879), and
 * not when the peer's certificate was rejected (esp-tls's verification flags), which no retry repairs. The delays are the SDK's own
 * reconnect delays (src/reconnect/policy.c): 500-750 ms, then 1,000-1,250 ms. Each attempt is a fresh client, so the native HTTP
 * policy's one deadline (onesay_native_http_begin) holds per attempt, with the same URL, headers and Idempotency-Key. */
#define ONESAY_CONTROL_CONNECT_RETRIES 2U

/* The two Device credential exchanges are never Consent-bound, so the SDK owns their key:
 * one "onesay-exchange-" plus 32 hex digits (128 bits from the hardware RNG) per logical exchange, reused only for that exchange's
 * one transport retry and never across exchanges. Your per-operation provider (one stable key per operation_id) would
 * replay the first exchange. */
static bool credential_exchange(const char *operation_id) {
    return strcmp(operation_id, "exchangeDeviceAccessToken") == 0 || strcmp(operation_id, "exchangeDeviceProvisioningCode") == 0;
}

static size_t fresh_exchange_key(char *output, size_t capacity) {
    static const char prefix[] = "onesay-exchange-", hex[] = "0123456789abcdef";
    uint8_t entropy[16];
    const size_t length = sizeof(prefix) - 1U + 2U * sizeof(entropy);
    if (capacity <= length) return 0U;
    esp_fill_random(entropy, sizeof(entropy));
    memcpy(output, prefix, sizeof(prefix) - 1U);
    for (size_t i = 0; i < sizeof(entropy); i++) {
        output[sizeof(prefix) - 1U + 2U * i] = hex[entropy[i] >> 4];
        output[sizeof(prefix) - 1U + 2U * i + 1U] = hex[entropy[i] & 0x0FU];
    }
    output[length] = '\0';
    onesay_secure_clear(entropy, sizeof(entropy));
    return length;
}

static bool safe_header(const char *value, size_t length) {
    if (value == NULL) return false;
    for (size_t index = 0; index < length; index++) {
        const unsigned char c = (unsigned char)value[index];
        if (c < 0x21U || c > 0x7eU) return false;
    }
    return true;
}

static esp_err_t receive_metadata(esp_http_client_event_t *event) {
    onesay_esp32_control_context_t *context = event->user_data;
    if (context == NULL || event->event_id != HTTP_EVENT_ON_HEADER) return ESP_OK;
    const char *key = event->header_key, *value = event->header_value;
    if (key == NULL || value == NULL) { context->workspace.invalid_headers = true; return ESP_FAIL; }
    const size_t length = strlen(value);
    if (strcasecmp(key, "Content-Type") == 0) {
        if (context->workspace.content_type_seen || length < 16U || strncasecmp(value, "application/json", 16U) != 0 ||
            (length > 16U && value[16] != ';')) context->workspace.invalid_headers = true;
        context->workspace.content_type_seen = true;
    } else if (strcasecmp(key, "X-OneSay-Request-ID") == 0) {
        if (context->workspace.request_id_seen || length < 5U || length >= sizeof(context->workspace.request_id) ||
            strncmp(value, "req_", 4U) != 0 || !safe_header(value, length)) context->workspace.invalid_headers = true;
        else memcpy(context->workspace.request_id, value, length + 1U);
        context->workspace.request_id_seen = true;
    } else if (strcasecmp(key, "Content-Encoding") == 0 && strcasecmp(value, "identity") != 0) {
        context->workspace.invalid_headers = true;
    }
    return context->workspace.invalid_headers ? ESP_FAIL : ESP_OK;
}

/* An answer that is not the Control API's own error (from a proxy in front of it, or a body that is not a Control error) maps by
 * status as LiveKit's generated twirp clients map an intermediary's answer (livekit/protocol a4f4b5c0c23f,
 * livekit/cloud_replay.twirp.go:2189-2221, twirpErrorFromIntermediary): 502, 503 and 504 are Unavailable, 429 is ResourceExhausted
 * (the SDK's rate_limited), 401 is Unauthenticated and 403 PermissionDenied (neither retryable, as upstream: the
 * reconnect policy refuses both). 404 (BadRoute) has no SDK value: it and every other status keep the given refusal. */
static onesay_err_t intermediary_error(int status, onesay_err_t otherwise) {
    if (status == 502 || status == 503 || status == 504) return ONESAY_ERR_SERVICE_UNAVAILABLE;
    if (status == 429) return ONESAY_ERR_RATE_LIMITED;
    if (status == 401) return ONESAY_ERR_AUTH;
    if (status == 403) return ONESAY_ERR_GRANT;
    return otherwise;
}

/* A Control error envelope: a JSON object whose "error" member is an object with a string
 * "code". twirp's errorFromResponse (cloud_replay.twirp.go:2146-2184) treats a body as an intermediary's only when no code decodes
 * from it (:2167); a body with a code the API does not know is its own answer (Internal), so such an envelope fails closed here. */
static bool control_error_envelope(const char *body, size_t length) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    bool present = false;
    if (onesay_json_parse_document(body, length, ONESAY_CONTROL_RESPONSE_BYTES, &document, tokens, ONESAY_JSON_TOKEN_LIMIT)) {
        const int error = onesay_json_field_index(&document, 0, "error");
        if (error >= 0 && document.tokens[error].type == JSMN_OBJECT) {
            const int code = onesay_json_field_index(&document, error, "code");
            present = code >= 0 && document.tokens[code].type == JSMN_STRING;
        }
    }
    onesay_json_secure_zero(tokens, sizeof(tokens));
    return present;
}

/* A 202's body, {"data":{"room_id","state":"preparing","retry_after_ms"}} (the
 * generated contract's shape), gives its retry_after_ms when it is an integer within the contract's 250-5,000; else 0. */
static uint32_t preparing_retry_after_ms(const char *body, size_t length) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    uint32_t hint = 0U;
    if (onesay_json_parse_document(body, length, ONESAY_CONTROL_RESPONSE_BYTES, &document, tokens, ONESAY_JSON_TOKEN_LIMIT)) {
        const int data = onesay_json_field_index(&document, 0, "data");
        if (data >= 0 && document.tokens[data].type == JSMN_OBJECT) {
            const int state = onesay_json_field_index(&document, data, "state");
            const int retry = onesay_json_field_index(&document, data, "retry_after_ms");
            uint64_t value = 0U;
            if (state >= 0 && document.tokens[state].type == JSMN_STRING && onesay_json_token_equals(&document, state, "preparing") &&
                onesay_json_parse_uint64(&document, retry, &value) && value >= 250U && value <= 5000U) hint = (uint32_t)value;
        }
    }
    onesay_json_secure_zero(tokens, sizeof(tokens));
    return hint;
}

static onesay_err_t server_error(onesay_esp32_control_context_t *context, int status) {
    onesay_err_t result = onesay_control_decode_error(context->workspace.response, context->workspace.response_length,
        status, context->workspace.request_id, &context->last_error);
    /* An answer that does not decode, such as a plain 500, keeps only its status, so a caller can tell it from a local refusal.
     * A body that is not a Control error envelope maps by its status as twirp maps an intermediary's (intermediary_error); an
     * envelope the registry does not match is the Control API's own answer and keeps the refusal. */
    if (result != ONESAY_OK) {
        context->last_error.http_status = status;
        return control_error_envelope(context->workspace.response, context->workspace.response_length) ? result :
            intermediary_error(status, result);
    }
    const onesay_control_error_definition_t *definition = onesay_control_error_find(context->last_error.code);
    /* Every code registered as 503 and retryable (service_unavailable, capability_authority_unavailable,
     * provider_unavailable, provider_rate_limited, usage_pipeline_unavailable) is one answer: retry later with the same key. The
     * registry row decides, before the canonical loop, which would read provider_unavailable as ONESAY_ERR_PROVIDER; the code stays
     * in last_error. */
    if (definition->http_status == 503 && definition->retryable) return ONESAY_ERR_SERVICE_UNAVAILABLE;
    if (strcmp(definition->category, "authentication") == 0) return ONESAY_ERR_AUTH;
    if (strcmp(definition->category, "authorization") == 0) return ONESAY_ERR_GRANT;
    /* The loop reaches the report-state values (resource_busy is client-only and never matches).
     * And service_unavailable, whose retryable stays in last_error. */
    for (int value = ONESAY_ERR_INVALID_ARG; value <= ONESAY_ERR_SERVICE_UNAVAILABLE; value++) {
        if (strcmp(onesay_error_canonical_code((onesay_err_t)value), definition->code) == 0) return (onesay_err_t)value;
    }
    /* Preserve the canonical record above; unsupported error classes fail closed
     * rather than turning e.g. a non-retryable quota rejection into a retry. */
    return ONESAY_ERR_INVALID_ARG;
}

static onesay_err_t execute_once(onesay_esp32_control_context_t *context,
    const char *operation_id, const uint8_t *bearer, size_t bearer_length,
    const char *body, size_t body_length,
    const char *delegation_id, size_t delegation_id_length, const onesay_control_target_t *target,
    const onesay_control_target_t *secondary_target, const char *exchange_key, bool *connect_failed) {
    const onesay_control_operation_t *operation = onesay_control_operation_find(operation_id);
    int observed_status = -1;
    if (connect_failed != NULL) *connect_failed = false;
    const char *server_code = NULL;
    esp_http_client_handle_t client = NULL;
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    char url[ONESAY_CONTROL_PATH_BYTES + sizeof(ONESAY_PLATFORM_CONTROL_API_PRODUCTION) + sizeof(ONESAY_PLATFORM_CONTROL_API_CUSTOM)] = {0};
    char resource_path[ONESAY_CONTROL_PATH_BYTES] = {0};
    size_t key_length = 0U;
    int written;
    onesay_delegation_selector_t selector;
    if (context != NULL) context->last_retry_after_ms = 0U; /* Only this answer's 202 sets it */
    if (context == NULL || !context->initialized || !atomic_load(&context->busy) || operation == NULL ||
        bearer_length > ONESAY_CONTROL_ACCESS_TOKEN_BYTES ||
        (operation->auth_required && (bearer_length == 0U || !safe_header((const char *)bearer, bearer_length))) ||
        (!operation->auth_required && bearer_length != 0U)) return result;
    const bool read_only = strcmp(operation->method, "GET") == 0;
    esp_http_client_method_t method;
    if (read_only) method = HTTP_METHOD_GET;
    else if (strcmp(operation->method, "POST") == 0) method = HTTP_METHOD_POST;
    else if (strcmp(operation->method, "PUT") == 0) method = HTTP_METHOD_PUT;
    else return result;
    /* A canonical GET has no body or mutation key. Mutation requirements are
     * unchanged; no caller-selected method is introduced, and only a credential
     * exchange is retried (once, same key; onesay_control_execute). */
    if (read_only ? (body != NULL || body_length != 0U || operation->idempotency_required) :
        (!operation->idempotency_required || body == NULL || body_length == 0U ||
         body_length >= ONESAY_CONTROL_REQUEST_BYTES || memchr(body, '\0', body_length) != NULL)) return result;
    /* No earlier call's request ID can reach this call's log line. */
    memset(context->workspace.request_id, 0, sizeof(context->workspace.request_id));
    if (!onesay_delegation_prepare_execution_selection("rest", 4U, operation_id, strlen(operation_id),
        delegation_id, delegation_id_length, &selector, sizeof(selector))) goto done;
    if (!onesay_control_prepare_resource_path_pair(operation_id, target, secondary_target, resource_path, sizeof(resource_path))) goto done;
    const char *origin = context->config.environment == ONESAY_ENVIRONMENT_CUSTOM ?
        ONESAY_PLATFORM_CONTROL_API_CUSTOM : ONESAY_PLATFORM_CONTROL_API_PRODUCTION;
    written = snprintf(url, sizeof(url), "%s%s", origin, resource_path);
    if (written < 0 || (size_t)written >= sizeof(url)) goto done;
    onesay_secure_clear(context->workspace.response, sizeof(context->workspace.response));
    onesay_secure_clear(context->workspace.authorization, sizeof(context->workspace.authorization));
    onesay_secure_clear(context->workspace.idempotency_key, sizeof(context->workspace.idempotency_key));
    memset(context->workspace.request_id, 0, sizeof(context->workspace.request_id));
    context->workspace.response_length = 0U;
    context->workspace.content_type_seen = context->workspace.request_id_seen = context->workspace.invalid_headers = false;
    if (!read_only && credential_exchange(operation_id)) {
        key_length = exchange_key == NULL ? 0U : strlen(exchange_key);
        result = ONESAY_ERR_INVALID_ARG;
        if (key_length >= sizeof(context->workspace.idempotency_key) || !onesay_http_idempotency_key_valid(exchange_key, key_length)) goto done;
        memcpy(context->workspace.idempotency_key, exchange_key, key_length + 1U);
    } else if (!read_only) {
        if (context->config.next_idempotency_key == NULL) goto done;
        result = context->config.next_idempotency_key(context->config.key_context, operation_id,
            context->workspace.idempotency_key, sizeof(context->workspace.idempotency_key), &key_length);
        if (result != ONESAY_OK) goto done;
        result = ONESAY_ERR_INVALID_ARG;
        if (!onesay_http_idempotency_key_valid(context->workspace.idempotency_key, key_length)) goto done;
        context->workspace.idempotency_key[key_length] = '\0';
    }
    const esp_http_client_config_t config = {
        .url = url, .method = method, .cert_pem = context->config.server_certificate,
        .cert_len = context->config.server_certificate_length, .crt_bundle_attach = context->config.certificate_bundle_attach,
        .timeout_ms = (int)context->config.request_timeout_ms, .buffer_size = 1024, .buffer_size_tx = 12288,
        .disable_auto_redirect = true, .max_authorization_retries = -1, .skip_cert_common_name_check = false,
        .event_handler = receive_metadata, .user_data = context,
    };
    if (bearer_length != 0U) {
        memcpy(context->workspace.authorization, "Bearer ", 7U);
        memcpy(context->workspace.authorization + 7U, bearer, bearer_length);
        context->workspace.authorization[7U + bearer_length] = '\0';
    }
    for (uint32_t attempt = 0U;; attempt++) {
        client = esp_http_client_init(&config);
        if (client == NULL) { result = ONESAY_ERR_NO_MEMORY; goto done; }
        result = ONESAY_ERR_INVALID_ARG;
        if (onesay_native_http_begin(client, (int)context->config.request_timeout_ms, 16384U, ONESAY_CONTROL_RESPONSE_BYTES) != ESP_OK) goto done;
        result = ONESAY_ERR_NO_MEMORY;
        if (selector.delegation_id[0] != '\0' && esp_http_client_set_header(client,
            ONESAY_DELEGATION_EXECUTION_HEADER, selector.delegation_id) != ESP_OK) goto done;
        if (esp_http_client_set_header(client, "Accept", "application/json") != ESP_OK) goto done;
        if (!read_only && (esp_http_client_set_header(client, "Content-Type", "application/json") != ESP_OK ||
            esp_http_client_set_header(client, "Idempotency-Key", context->workspace.idempotency_key) != ESP_OK)) goto done;
        if (bearer_length != 0U &&
            esp_http_client_set_header(client, "Authorization", context->workspace.authorization) != ESP_OK) goto done;
        result = ONESAY_ERR_WIFI_UNAVAILABLE;
        const esp_err_t opened = esp_http_client_open(client, (int)body_length);
        if (opened == ESP_OK) break;
        if (opened != ESP_ERR_HTTP_CONNECT) goto done; /* a failure of the request write: bytes may be on the wire */
        int tls_code = 0, tls_flags = 0;
        const esp_err_t tls_error = esp_http_client_get_and_clear_last_tls_error(client, &tls_code, &tls_flags);
        (void)tls_error; /* read only by the log lines below */
        if (tls_flags != 0 || attempt >= ONESAY_CONTROL_CONNECT_RETRIES) {
            /* The final connect error: a rejected certificate, or the last allowed attempt. No request byte was sent. */
            if (connect_failed != NULL) *connect_failed = true;
            ESP_LOGW(TAG, "Control %s connect failed: attempt=%" PRIu32 " err=0x%x tls_err=0x%x tls_code=-0x%04x tls_flags=0x%x",
                operation_id, attempt + 1U, (unsigned int)opened, (unsigned int)tls_error, (unsigned int)tls_code, (unsigned int)tls_flags);
            goto done;
        }
        const uint32_t delay_ms = onesay_reconnect_delay_ms(attempt + 1U, esp_random());
        ESP_LOGW(TAG, "Control %s connect failed: attempt=%" PRIu32 " err=0x%x tls_err=0x%x tls_code=-0x%04x; retry %" PRIu32 "/%u in %" PRIu32 " ms",
            operation_id, attempt + 1U, (unsigned int)opened, (unsigned int)tls_error, (unsigned int)tls_code, attempt + 1U,
            ONESAY_CONTROL_CONNECT_RETRIES, delay_ms);
        esp_http_client_cleanup(client);
        client = NULL;
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
    if ((!read_only && esp_http_client_write(client, body, (int)body_length) != (int)body_length) ||
        esp_http_client_fetch_headers(client) < 0) goto done;
    /* Read the status before the header checks, so even a refused response is logged with it. */
    observed_status = esp_http_client_get_status_code(client);
    result = ONESAY_ERR_INVALID_ARG;
    if (!context->workspace.content_type_seen || !context->workspace.request_id_seen || context->workspace.invalid_headers) {
        /* An answer without the Control API's headers came from in front of it (a proxy while the API restarts). Its body is
         * never read; an intermediary's status maps as twirp maps it (intermediary_error), and last_error keeps only that status,
         * so an empty code tells it from the Control API's own answer. Any other status still fails closed. */
        result = intermediary_error(observed_status, ONESAY_ERR_INVALID_ARG);
        if (result != ONESAY_ERR_INVALID_ARG) {
            memset(&context->last_error, 0, sizeof(context->last_error));
            context->last_error.http_status = observed_status;
        }
        goto done;
    }
    const int status = observed_status;
    /* A redirect is rejected without a follow-up request or credential replay. */
    if (status >= 300 && status < 400) goto done;
    while (!esp_http_client_is_complete_data_received(client) || context->workspace.response_length == 0U) {
        const size_t remaining = sizeof(context->workspace.response) - context->workspace.response_length;
        if (remaining == 0U) { result = ONESAY_ERR_BUFFER_OVERFLOW; goto done; }
        const int count = esp_http_client_read(client, context->workspace.response + context->workspace.response_length, (int)remaining);
        if (count < 0) { result = ONESAY_ERR_WIFI_UNAVAILABLE; goto done; }
        if (count == 0) break;
        context->workspace.response_length += (size_t)count;
    }
    if (context->workspace.response_length > ONESAY_CONTROL_RESPONSE_BYTES ||
        !esp_http_client_is_complete_data_received(client) || context->workspace.invalid_headers) goto done;
    context->workspace.response[context->workspace.response_length] = '\0';
    /* 202 Accepted is not a completed result (for example an RTC Room still
     * being prepared): the same key replays it, so the caller retries
     * later with a new key. Its body is not delivered, except its retry_after_ms,
     * kept for onesay_esp32_control_last_retry_after_ms. */
    result = status == operation->success_status ? ONESAY_OK :
        (status == 202 ? ONESAY_ERR_RESOURCE_BUSY : (status >= 400 ? server_error(context, status) : ONESAY_ERR_INVALID_ARG));
    if (status == 202 && result == ONESAY_ERR_RESOURCE_BUSY)
        context->last_retry_after_ms = preparing_retry_after_ms(context->workspace.response, context->workspace.response_length);
    if (status >= 400 && context->last_error.code[0] != '\0') server_code = context->last_error.code;
done:
    /* One info line per Control call: the operation, the HTTP status (-1 when no response arrived), the response's
     * request ID ("-" when absent or rejected) and the SDK result. No key, token, body or credential is logged. */
    ESP_LOGI(TAG, "Control %s status=%d request_id=%s result=%d", operation_id, observed_status,
        context->workspace.request_id[0] != '\0' ? context->workspace.request_id : "-", (int)result);
    /* A decoded error's code, which onesay_control_decode_error took from the generated registry. */
    if (server_code != NULL) ESP_LOGI(TAG, "Control %s code=%s", operation_id, server_code);
    onesay_secure_clear(resource_path, sizeof(resource_path));
    onesay_secure_clear(&selector, sizeof(selector));
    if (client != NULL) esp_http_client_cleanup(client);
    onesay_secure_clear(url, sizeof(url));
    onesay_secure_clear(context->workspace.authorization, sizeof(context->workspace.authorization));
    onesay_secure_clear(context->workspace.idempotency_key, sizeof(context->workspace.idempotency_key));
    if (result != ONESAY_OK) {
        onesay_secure_clear(context->workspace.response, sizeof(context->workspace.response));
        context->workspace.response_length = 0U;
    }
    return result;
}

onesay_err_t onesay_control_execute(onesay_esp32_control_context_t *context,
    const char *operation_id, const uint8_t *bearer, size_t bearer_length,
    const char *body, size_t body_length,
    const char *delegation_id, size_t delegation_id_length, const onesay_control_target_t *target,
    const onesay_control_target_t *secondary_target) {
    if (operation_id == NULL || !credential_exchange(operation_id)) {
        return execute_once(context, operation_id, bearer, bearer_length, body, body_length, delegation_id,
            delegation_id_length, target, secondary_target, NULL, NULL);
    }
    /* One logical exchange: one fresh key, and one transport retry with that same key, so a completed exchange is replayed by
     * the server instead of being issued twice. A later exchange gets a new key. */
    /* A connect failure already had its own retries inside execute_once, so only a failure after
     * the connection opened takes this one. */
    char key[ONESAY_HTTP_IDEMPOTENCY_KEY_MAX_BYTES + 1U];
    bool connect_failed = false;
    onesay_err_t result = fresh_exchange_key(key, sizeof(key)) == 0U ? ONESAY_ERR_INVALID_ARG :
        execute_once(context, operation_id, bearer, bearer_length, body, body_length, delegation_id, delegation_id_length,
            target, secondary_target, key, &connect_failed);
    if (result == ONESAY_ERR_WIFI_UNAVAILABLE && !connect_failed) {
        result = execute_once(context, operation_id, bearer, bearer_length, body, body_length, delegation_id, delegation_id_length,
            target, secondary_target, key, NULL);
    }
    onesay_secure_clear(key, sizeof(key));
    return result;
}
