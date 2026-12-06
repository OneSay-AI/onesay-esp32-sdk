#ifndef ONESAY_ESP32_CONTROL_H
#define ONESAY_ESP32_CONTROL_H

#include <stdatomic.h>
#include "onesay_client.h"
#include "onesay_control_contract.h"
#include "onesay_http_idempotency.h"

#define ONESAY_CONTROL_RESPONSE_BYTES 16384U
#define ONESAY_CONTROL_REQUEST_BYTES 4096U
#define ONESAY_CONTROL_PATH_BYTES 256U
#define ONESAY_CONTROL_ACCESS_TOKEN_BYTES ONESAY_CONTROL_ACCESS_TOKEN_MAX_LENGTH

typedef struct {
    char access_token[ONESAY_CONTROL_ACCESS_TOKEN_BYTES + 1U];
    char expires_at[40];
} onesay_control_token_t;

/* Display-once credential handoff. Caller must persist securely and erase this
 * entire value with onesay_esp32_control_clear_credential after consumption. */
typedef struct {
    char credential_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    uint8_t device_secret[ONESAY_MAX_DEVICE_SECRET_BYTES + 1U];
    size_t device_secret_length;
} onesay_esp32_device_credential_t;

typedef struct {
    int http_status;
    char code[80];
    char request_id[80];
    bool retryable;
} onesay_esp32_control_error_t;

/* One named resource target; nested canonical paths require a second target.
 * Counted, untrusted values are borrowed for the synchronous call only. */
typedef struct {
    const char *name;
    size_t name_length;
    const char *id;
    size_t id_length;
} onesay_control_target_t;
/* Resource paths only: no caller URL, query, escaping or registry-symbol path.
 * Failure clears min(capacity, ONESAY_CONTROL_PATH_BYTES) writable bytes. */
bool onesay_control_prepare_resource_path(const char *operation_id, const onesay_control_target_t *target,
    char *output, size_t capacity);
/* Both targets are ordered exactly as the canonical template. The single-target
 * entry above rejects a nested operation. Neither API grants server authority. */
bool onesay_control_prepare_resource_path_pair(const char *operation_id, const onesay_control_target_t *target,
    const onesay_control_target_t *secondary_target, char *output, size_t capacity);

typedef struct {
    const char *operation_id;
    const onesay_control_target_t *target;
    const uint8_t *bearer;
    size_t bearer_length;
    const char *body;
    size_t body_length;
    const char *delegation_id;
    size_t delegation_id_length;
    const onesay_control_target_t *secondary_target;
} onesay_esp32_control_request_t;
/* Successful HTTP response bytes are borrowed only until the callback returns.
 * Use the corresponding canonical decoder; transport success is not validation
 * of the Resource body. Reentrant requests are rejected while the callback runs. */
typedef onesay_err_t (*onesay_esp32_control_response_fn)(void *context, const char *response, size_t length);

/* Return one stable key for each logical operation; no HTTP retry is performed.
 * Renewals/new tickets need new keys. For a Consent-bound (delegated) call it is the
 * key bound to that operation's Consent. The callback must not log credential data.
 * It is not called for exchangeDeviceAccessToken or exchangeDeviceProvisioningCode:
 * the SDK gives each logical exchange its own fresh key (128 bits from the hardware
 * RNG), reused only for that exchange's one transport retry. Each Control call logs
 * one info line: operation, HTTP status, response request ID and SDK result. */
typedef onesay_err_t (*onesay_esp32_control_key_fn)(void *context, const char *operation_id,
    char *output, size_t capacity, size_t *length);

typedef struct {
    onesay_environment_t environment;
    char device_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char project_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char environment_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char application_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    const char *server_certificate;
    size_t server_certificate_length;
    int (*certificate_bundle_attach)(void *configuration);
    uint32_t request_timeout_ms;
    onesay_esp32_control_key_fn next_idempotency_key;
    void *key_context;
} onesay_esp32_control_config_t;

typedef struct {
    onesay_esp32_control_config_t config;
    onesay_esp32_control_error_t last_error;
    /* The last 202's retry_after_ms; read it with
     * onesay_esp32_control_last_retry_after_ms. */
    uint32_t last_retry_after_ms;
    char source_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char room_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    bool initialized;
    atomic_bool busy;
    /* Caller-owned private workspace. Never log/copy it. Public calls erase
     * transient credentials, tokens, bodies and headers on every exit. */
    struct {
        char body[ONESAY_CONTROL_REQUEST_BYTES];
        char response[ONESAY_CONTROL_RESPONSE_BYTES + 1U];
        size_t response_length;
        char authorization[ONESAY_CONTROL_ACCESS_TOKEN_BYTES + 8U];
        char idempotency_key[ONESAY_HTTP_IDEMPOTENCY_KEY_MAX_BYTES + 1U];
        onesay_control_token_t token;
        char request_id[80];
        bool content_type_seen;
        bool request_id_seen;
        bool invalid_headers;
    } workspace;
} onesay_esp32_control_context_t;

/* Certificate memory and key callback remain caller-owned for this lifetime.
 * Lifecycle calls require external serialization, as with the client itself. */
onesay_err_t onesay_esp32_control_init(onesay_esp32_control_context_t *context,
    const onesay_esp32_control_config_t *config);
onesay_err_t onesay_esp32_control_deinit(onesay_esp32_control_context_t *context);
/* Canonical GET or idempotent POST/PUT through the shared adapter. GET requires
 * body == NULL and body_length == 0; it never requests/sends an idempotency key.
 * Mutations require their exact nonempty body and one stable operation key.
 * Caller supplies an independent bearer; no Token substitution,
 * automatic retry, global delegation or caller-controlled origin is provided.
 * A 202 Accepted answer to any operation is not a completed result and returns
 * ONESAY_ERR_RESOURCE_BUSY without delivering the body; the same key keeps
 * replaying it, so retry later with a new key.
 * A 503 with a code registered as retryable (service_unavailable,
 * capability_authority_unavailable, provider_unavailable, provider_rate_limited,
 * usage_pipeline_unavailable) returns ONESAY_ERR_SERVICE_UNAVAILABLE: nothing
 * was recorded, so retry later with the same key; last_error keeps which code
 * it was. An answer that is not a Control error, such as a proxy's while
 * Control restarts, returns ONESAY_ERR_SERVICE_UNAVAILABLE for 502, 503 or 504
 * and ONESAY_ERR_RATE_LIMITED for 429, with last_error's code empty: retry
 * later with the same key. Such a 401 returns ONESAY_ERR_AUTH and such a 403
 * ONESAY_ERR_GRANT; neither is retried. An error body with a code this SDK
 * does not know at that status returns ONESAY_ERR_INVALID_ARG.
 * Request storage must remain valid throughout this synchronous call. */
onesay_err_t onesay_esp32_control_request(onesay_esp32_control_context_t *context,
    const onesay_esp32_control_request_t *request, onesay_esp32_control_response_fn response, void *response_context);
onesay_err_t onesay_esp32_control_set_binding(onesay_esp32_control_context_t *context,
    const char *source_id, const char *room_id);
onesay_control_plane_t onesay_esp32_control_plane(onesay_esp32_control_context_t *context);

/* Exchange against the configured expected Device/Project/Environment/Application.
 * Input is UTF-8 and is borrowed only for this call; caller erases its own code.
 * Output must not overlap input/context. No storage or automatic retry occurs.
 * Failed calls erase the complete output; successful calls transfer its custody. */
onesay_err_t onesay_esp32_control_exchange_provisioning(onesay_esp32_control_context_t *context,
    const uint8_t *code, size_t code_length, onesay_esp32_device_credential_t *output);
void onesay_esp32_control_clear_credential(onesay_esp32_device_credential_t *credential);

/* The device's owner creates the Device and Source separately. This replaces only the Device report.
 * Long-lived secrets are used exclusively for a fresh short-token exchange. */
onesay_err_t onesay_esp32_control_publish_capabilities(onesay_esp32_control_context_t *context,
    const uint8_t *device_secret, size_t device_secret_length, bool audio_input);


/* Canonical server code/request ID/retryability survive coarse SDK error mapping.
 * An answer that does not decode keeps only http_status, with an empty code.
 * Unmapped server errors stop automatic reconnect; no body/message is retained. */
onesay_esp32_control_error_t onesay_esp32_control_last_error(const onesay_esp32_control_context_t *context);

/* After a call that returned ONESAY_ERR_RESOURCE_BUSY for a 202 (an RTC Room
 * still being prepared), the server's retry_after_ms (250-5,000) to wait before the next attempt with a new key; 0 when
 * the last answer was not such a 202 or carried no valid hint (the caller then uses its own backoff). */
uint32_t onesay_esp32_control_last_retry_after_ms(const onesay_esp32_control_context_t *context);

#endif
