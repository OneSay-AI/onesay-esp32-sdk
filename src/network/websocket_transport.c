#include "onesay_esp32_websocket.h"
#include "onesay_delegation_contract.h"
#include "delegation_execution.h"
#include "../protocol/json.h"
#include "../protocol/canonical_json_internal.h"
#include "../protocol/message_id.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "esp_timer.h"
#include "esp_websocket_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#if !defined(CONFIG_MBEDTLS_HAVE_TIME) || !CONFIG_MBEDTLS_HAVE_TIME || \
    !defined(CONFIG_MBEDTLS_HAVE_TIME_DATE) || !CONFIG_MBEDTLS_HAVE_TIME_DATE
#error "OneSay native TLS requires certificate validity-date verification and a valid host clock"
#endif
#if (defined(CONFIG_ESP_TLS_INSECURE) && CONFIG_ESP_TLS_INSECURE) || \
    (defined(CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY) && CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY)
#error "OneSay native TLS requires server certificate verification; insecure TLS configuration is forbidden"
#endif

/* The ESP-IDF client's own task runs the TLS
 * handshake and websocket_event_handler; its 4 KiB default overflowed on an ESP32-S3-BOX-3. The size is the Kconfig option (8192 by default). */
#ifdef CONFIG_ONESAY_WEBSOCKET_TASK_STACK_SIZE
#define ONESAY_ESP32_WEBSOCKET_TASK_STACK_BYTES CONFIG_ONESAY_WEBSOCKET_TASK_STACK_SIZE
#else
#define ONESAY_ESP32_WEBSOCKET_TASK_STACK_BYTES 8192
#endif
_Static_assert(ONESAY_ESP32_WEBSOCKET_TASK_STACK_BYTES >= 6144 && ONESAY_ESP32_WEBSOCKET_TASK_STACK_BYTES <= 16384,
    "the WebSocket client task stack is 6144..16384 bytes");

#define ONESAY_WEBSOCKET_CONNECTING 1
#define ONESAY_WEBSOCKET_CONNECTED 2
#define ONESAY_WEBSOCKET_FAILED -1
#define ONESAY_OSAF_HEADER_BYTES 32U

static void secure_zero(void *value, size_t length) {
    volatile uint8_t *bytes = (volatile uint8_t *)value;
    while (length > 0U) {
        *bytes++ = 0U;
        length--;
    }
}

static uint32_t read_u32_be(const uint8_t *bytes) {
    return ((uint32_t)bytes[0] << 24U) |
        ((uint32_t)bytes[1] << 16U) |
        ((uint32_t)bytes[2] << 8U) |
        (uint32_t)bytes[3];
}

static uint16_t read_u16_be(const uint8_t *bytes) {
    return (uint16_t)(((uint16_t)bytes[0] << 8U) | bytes[1]);
}

static uint64_t read_u64_be(const uint8_t *bytes) {
    uint64_t value = 0U;
    size_t index;
    for (index = 0U; index < 8U; index++) value = (value << 8U) | bytes[index];
    return value;
}

static bool valid_ticket(const char *ticket, size_t length) {
    size_t index;
    if (ticket == NULL || length <= 5U || length >= ONESAY_MAX_TICKET_BYTES ||
        memcmp(ticket, "rtkt_", 5U) != 0) return false;
    for (index = 0U; index < length; index++) {
        const char value = ticket[index];
        if (!((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
            (value >= '0' && value <= '9') || value == '-' || value == '_' || value == '.' || value == '~')) {
            return false;
        }
    }
    return true;
}

static bool valid_timestamp(const char *value) {
    size_t index;
    size_t length = 0U;
    if (value == NULL) return false;
    while (length < 40U && value[length] != '\0') length++;
    if (length < 20U || length >= 40U) return false;
    for (index = 0U; index < length; index++) {
        const char character = value[index];
        if (!((character >= '0' && character <= '9') || character == '-' || character == ':' ||
            character == 'T' || character == 'Z' || character == '+' || character == '.')) return false;
    }
    return value[4] == '-' && value[7] == '-' && value[10] == 'T';
}

static onesay_err_t map_websocket_error(const esp_websocket_event_data_t *event) {
    if (event != NULL) {
        if (event->error_handle.esp_tls_cert_verify_flags != 0 || event->error_handle.esp_tls_stack_err != 0) {
            return ONESAY_ERR_TLS;
        }
        if (event->error_handle.esp_ws_handshake_status_code == 401) return ONESAY_ERR_TICKET_EXPIRED;
        if (event->error_handle.esp_ws_handshake_status_code == 403) return ONESAY_ERR_GRANT;
    }
    return ONESAY_ERR_WIFI_UNAVAILABLE;
}

/* A policy close that follows a canonical rejection event (grant_missing or the Device's own report
 * state) keeps the queued event drainable, so the client reads the exact code before the close. */
static bool policy_close_error(onesay_err_t error) {
    return error == ONESAY_ERR_GRANT || error == ONESAY_ERR_CAPABILITY_REPORT_MISSING || error == ONESAY_ERR_CAPABILITY_REPORT_STALE ||
        error == ONESAY_ERR_CAPABILITY_UNAVAILABLE;
}

static bool close_reason_is(const uint8_t *reason, size_t length, const char *expected) {
    const size_t bytes = strlen(expected);
    return reason != NULL && length == bytes && memcmp(reason, expected, bytes) == 0;
}

static void set_terminal_error(onesay_esp32_websocket_context_t *context, onesay_err_t error) {
    int expected = atomic_load_explicit(&context->terminal_error, memory_order_relaxed);
    if (error != ONESAY_OK && error != ONESAY_ERR_WIFI_UNAVAILABLE && !policy_close_error(error)) {
        atomic_store_explicit(&context->drain_policy_close, false, memory_order_release);
    }
    // A queued canonical rejection outranks a later transport-loss notification.
    while (expected == ONESAY_OK || (expected == ONESAY_ERR_WIFI_UNAVAILABLE && error != ONESAY_ERR_WIFI_UNAVAILABLE)) {
        if (atomic_compare_exchange_weak_explicit(&context->terminal_error, &expected, error,
            memory_order_release, memory_order_relaxed)) break;
    }
}

static onesay_err_t connection_error(onesay_esp32_websocket_context_t *context) {
    const onesay_err_t terminal = (onesay_err_t)atomic_load_explicit(&context->terminal_error, memory_order_acquire);
    // Keep the peer's known policy separate from parser/decoder errors. A
    // closed transport may drain queued events; a hard parse error never may.
    if (terminal == ONESAY_ERR_WIFI_UNAVAILABLE &&
        atomic_load_explicit(&context->protocol_policy_close, memory_order_acquire)) return ONESAY_ERR_PROTOCOL;
    return terminal;
}

static bool known_protocol_policy_close(uint16_t code, const uint8_t *reason, size_t length) {
    static const char *reasons[] = {"frame_invalid", "frame_too_large", "protocol_version_unsupported", "protocol_sequence_conflict", "signal_not_found", "message_id_conflict", "quota_exceeded"};
    if (code != 1008U || reason == NULL) return false;
    for (size_t index = 0U; index < sizeof(reasons) / sizeof(reasons[0]); index++) {
        if (length == strlen(reasons[index]) && memcmp(reason, reasons[index], length) == 0) return true;
    }
    return false;
}

static void enqueue_message(onesay_esp32_websocket_context_t *context) {
    const uint32_t write_index = (uint32_t)atomic_load_explicit(&context->write_index, memory_order_relaxed);
    const uint32_t read_index = (uint32_t)atomic_load_explicit(&context->read_index, memory_order_acquire);
    const size_t slot = write_index % ONESAY_ESP32_WEBSOCKET_QUEUE_SLOTS;
    if (write_index - read_index >= ONESAY_ESP32_WEBSOCKET_QUEUE_SLOTS) {
        set_terminal_error(context, ONESAY_ERR_BUFFER_OVERFLOW);
        return;
    }
    memcpy(context->message_slots[slot], context->receive_assembly, context->receive_assembly_length + 1U);
    context->message_lengths[slot] = context->receive_assembly_length;
    atomic_store_explicit(&context->write_index, write_index + 1U, memory_order_release);
}

static onesay_err_t close_error(uint16_t code, const uint8_t *reason, size_t length) {
    if (code == 1008U && length == 13U && reason != NULL && memcmp(reason, "grant_missing", 13U) == 0) {
        return ONESAY_ERR_GRANT;
    }
    if (code == 1008U && close_reason_is(reason, length, "device_capability_report_missing")) return ONESAY_ERR_CAPABILITY_REPORT_MISSING;
    if (code == 1008U && close_reason_is(reason, length, "device_capability_report_stale")) return ONESAY_ERR_CAPABILITY_REPORT_STALE;
    if (code == 1008U && close_reason_is(reason, length, "device_capability_unavailable")) return ONESAY_ERR_CAPABILITY_UNAVAILABLE;
    if (code == 0U || code == 1000U || code == 1001U || code == 1011U ||
        (code == 1008U && length == 17U && reason != NULL && memcmp(reason, "heartbeat_timeout", 17U) == 0)) {
        return ONESAY_ERR_WIFI_UNAVAILABLE;
    }
    return ONESAY_ERR_PROTOCOL;
}

static void receive_close(onesay_esp32_websocket_context_t *context) {
    const size_t length = context->receive_frame_length;
    onesay_err_t error = ONESAY_ERR_PROTOCOL;
    if (length == 0U) {
        error = ONESAY_ERR_WIFI_UNAVAILABLE;
    } else if (length >= 2U) {
        const uint16_t code = (uint16_t)(((uint16_t)context->receive_control[0] << 8U) | context->receive_control[1]);
        // Native DATA arrives before upstream sets close_status_code. Read the
        // bounded body; never infer a retry from the close code alone.
        if (code != 0U) error = close_error(code, context->receive_control + 2U, length - 2U);
        if (known_protocol_policy_close(code, context->receive_control + 2U, length - 2U)) {
            atomic_store_explicit(&context->protocol_policy_close, true, memory_order_release);
            error = ONESAY_ERR_WIFI_UNAVAILABLE;
        }
    }
    // This exact policy close follows canonical JSON rejection events. Preserve
    // their queue for decoding; unknown/malformed closes still fail immediately.
    if (policy_close_error(error)) atomic_store_explicit(&context->drain_policy_close, true, memory_order_release);
    set_terminal_error(context, error);
    atomic_store_explicit(&context->connection_state, ONESAY_WEBSOCKET_FAILED, memory_order_release);
}

static void receive_data(
    onesay_esp32_websocket_context_t *context,
    const esp_websocket_event_data_t *event
) {
    size_t offset;
    size_t data_length;
    size_t payload_length;
    if (event == NULL || event->data_len < 0 || event->payload_len < 0 || event->payload_offset < 0 ||
        (event->data_len > 0 && event->data_ptr == NULL)) {
        set_terminal_error(context, ONESAY_ERR_PROTOCOL);
        return;
    }
    offset = (size_t)event->payload_offset;
    data_length = (size_t)event->data_len;
    payload_length = (size_t)event->payload_len;
    if (atomic_load_explicit(&context->terminal_error, memory_order_acquire) != ONESAY_OK) return;
    if (offset > payload_length || data_length > payload_length - offset) {
        set_terminal_error(context, ONESAY_ERR_PROTOCOL);
        return;
    }
    if (offset == 0U) {
        const bool control = event->op_code == 0x08U || event->op_code == 0x09U || event->op_code == 0x0aU;
        if (context->receive_frame_active ||
            (control && (!event->fin || payload_length > sizeof(context->receive_control))) ||
            (!control && event->op_code != 0x01U && event->op_code != 0x00U) ||
            (event->op_code == 0x01U && context->receive_message_active) ||
            (event->op_code == 0x00U && !context->receive_message_active)) {
            set_terminal_error(context, ONESAY_ERR_PROTOCOL);
            return;
        }
        if (!control && payload_length > ONESAY_ESP32_WEBSOCKET_CONTROL_BYTES - context->receive_assembly_length) {
            set_terminal_error(context, ONESAY_ERR_BUFFER_OVERFLOW);
            return;
        }
        if (event->op_code == 0x01U) context->receive_message_active = true;
        context->receive_frame_length = payload_length;
        context->receive_frame_offset = 0U;
        context->receive_frame_opcode = event->op_code;
        context->receive_frame_fin = event->fin;
        context->receive_frame_active = true;
    }
    if (!context->receive_frame_active || offset != context->receive_frame_offset ||
        payload_length != context->receive_frame_length || event->op_code != context->receive_frame_opcode ||
        event->fin != context->receive_frame_fin) {
        set_terminal_error(context, ONESAY_ERR_PROTOCOL);
        return;
    }
    if (event->op_code >= 0x08U) {
        if (data_length != 0U) memcpy(context->receive_control + offset, event->data_ptr, data_length);
    } else {
        if (data_length != 0U) memcpy(context->receive_assembly + context->receive_assembly_length, event->data_ptr, data_length);
        context->receive_assembly_length += data_length;
    }
    context->receive_frame_offset += data_length;
    if (context->receive_frame_offset != payload_length) return;
    context->receive_frame_active = false;
    // FIN describes a WebSocket frame, not the last native callback chunk.
    if (event->op_code >= 0x08U) {
        if (event->op_code == 0x08U) receive_close(context);
        secure_zero(context->receive_control, sizeof(context->receive_control));
        return; // Upstream owns Ping/Pong responses; these are never JSON.
    }
    if (!event->fin) return;
    if (context->receive_assembly_length == 0U) {
        set_terminal_error(context, ONESAY_ERR_PROTOCOL);
        return;
    }
    context->receive_assembly[context->receive_assembly_length] = '\0';
    enqueue_message(context);
    secure_zero(context->receive_assembly, context->receive_assembly_length + 1U);
    context->receive_assembly_length = 0U;
    context->receive_message_active = false;
}

static void websocket_event_handler(
    void *handler_context,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data
) {
    onesay_esp32_websocket_context_t *context = (onesay_esp32_websocket_context_t *)handler_context;
    (void)event_base;
    if (context == NULL || atomic_load_explicit(&context->closing, memory_order_acquire)) return;
    switch ((esp_websocket_event_id_t)event_id) {
        case WEBSOCKET_EVENT_CONNECTED:
            atomic_store_explicit(&context->connection_established, true, memory_order_release);
            atomic_store_explicit(&context->connection_state, ONESAY_WEBSOCKET_CONNECTED, memory_order_release);
            break;
        case WEBSOCKET_EVENT_DATA:
            receive_data(context, (const esp_websocket_event_data_t *)event_data);
            break;
        case WEBSOCKET_EVENT_ERROR:
            set_terminal_error(context, map_websocket_error((const esp_websocket_event_data_t *)event_data));
            atomic_store_explicit(&context->connection_state, ONESAY_WEBSOCKET_FAILED, memory_order_release);
            break;
        case WEBSOCKET_EVENT_CLOSED:
            {
                if (atomic_load_explicit(&context->terminal_error, memory_order_acquire) == ONESAY_OK) {
                    const esp_websocket_event_data_t *event = (const esp_websocket_event_data_t *)event_data;
                    const int code = event == NULL ? 0 : event->close_status_code;
                    set_terminal_error(context, code < 0 || code > UINT16_MAX ? ONESAY_ERR_PROTOCOL :
                        close_error((uint16_t)code, NULL, 0U));
                }
                atomic_store_explicit(&context->connection_state, ONESAY_WEBSOCKET_FAILED, memory_order_release);
            }
            break;
        case WEBSOCKET_EVENT_DISCONNECTED:
            {
                set_terminal_error(context, ONESAY_ERR_WIFI_UNAVAILABLE);
                atomic_store_explicit(&context->connection_state, ONESAY_WEBSOCKET_FAILED, memory_order_release);
            }
            break;
        default:
            break;
    }
}

onesay_esp32_websocket_config_t onesay_esp32_websocket_default_config(void) {
    onesay_esp32_websocket_config_t config;
    memset(&config, 0, sizeof(config));
    config.connect_timeout_ms = ONESAY_ESP32_WEBSOCKET_DEFAULT_CONNECT_TIMEOUT_MS;
    config.network_timeout_ms = ONESAY_ESP32_WEBSOCKET_DEFAULT_NETWORK_TIMEOUT_MS;
    config.write_timeout_ms = ONESAY_ESP32_WEBSOCKET_DEFAULT_WRITE_TIMEOUT_MS;
    return config;
}

onesay_err_t onesay_esp32_websocket_init(
    onesay_esp32_websocket_context_t *context,
    const onesay_esp32_websocket_config_t *config
) {
    bool certificate_source;
    if (context == NULL || config == NULL) return ONESAY_ERR_INVALID_ARG;
    certificate_source = (config->server_certificate != NULL && config->server_certificate_length > 0U) ||
        config->certificate_bundle_attach != NULL;
    if (!certificate_source || config->connect_timeout_ms == 0U || config->network_timeout_ms == 0U ||
        config->write_timeout_ms == 0U || config->on_text_message == NULL || config->now == NULL) {
        return ONESAY_ERR_INVALID_ARG;
    }
#if !defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE) || !CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
    if (config->certificate_bundle_attach != NULL && config->server_certificate == NULL) {
        return ONESAY_ERR_TLS;
    }
#endif
    memset(context, 0, sizeof(*context));
    context->config = *config;
    atomic_init(&context->write_index, 0U);
    atomic_init(&context->read_index, 0U);
    atomic_init(&context->connection_state, 0);
    atomic_init(&context->connection_established, false);
    atomic_init(&context->terminal_error, ONESAY_OK);
    atomic_init(&context->drain_policy_close, false);
    atomic_init(&context->protocol_policy_close, false);
    atomic_init(&context->closing, false);
    context->configured = true;
    return ONESAY_OK;
}

static onesay_err_t release_client(onesay_esp32_websocket_context_t *context, bool clean_close) {
    esp_websocket_client_handle_t client = (esp_websocket_client_handle_t)context->client_handle;
    const bool was_closing = atomic_exchange_explicit(&context->closing, true, memory_order_acq_rel);
    if (client != NULL) {
        esp_err_t stopped;
        if (clean_close && context->connected && !was_closing &&
            atomic_load_explicit(&context->terminal_error, memory_order_acquire) == ONESAY_OK) {
            stopped = esp_websocket_client_close(client, pdMS_TO_TICKS(context->config.write_timeout_ms));
        } else {
            stopped = esp_websocket_client_stop(client);
        }
        if (stopped != ESP_OK || esp_websocket_client_destroy(client) != ESP_OK) {
            // Native callbacks may still be running. Retain both the handle and
            // caller-owned storage; only an explicit close retry may release it.
            return ONESAY_ERR_WIFI_UNAVAILABLE;
        }
    }
    context->client_handle = NULL;
    context->connected = false;
    context->receive_assembly_length = 0U;
    context->receive_frame_length = 0U;
    context->receive_frame_offset = 0U;
    context->receive_frame_active = false;
    context->receive_message_active = false;
    secure_zero(context->receive_control, sizeof(context->receive_control));
    secure_zero(context->uri, sizeof(context->uri));
    secure_zero(context->receive_assembly, sizeof(context->receive_assembly));
    // Native destruction has joined its callbacks. Only now can the caller's
    // receive queue be erased and reused by another connection.
    secure_zero(context->message_slots, sizeof(context->message_slots));
    secure_zero(context->message_lengths, sizeof(context->message_lengths));
    atomic_store_explicit(&context->read_index, 0U, memory_order_relaxed);
    atomic_store_explicit(&context->write_index, 0U, memory_order_relaxed);
    atomic_store_explicit(&context->connection_state, 0, memory_order_release);
    atomic_store_explicit(&context->connection_established, false, memory_order_release);
    atomic_store_explicit(&context->drain_policy_close, false, memory_order_release);
    atomic_store_explicit(&context->protocol_policy_close, false, memory_order_release);
    atomic_store_explicit(&context->closing, false, memory_order_release);
    return ONESAY_OK;
}

static onesay_err_t connect_transport(
    void *opaque_context,
    const char *realtime_url,
    const char *subprotocol,
    const char *ticket,
    size_t ticket_length
) {
    onesay_esp32_websocket_context_t *context = (onesay_esp32_websocket_context_t *)opaque_context;
    esp_websocket_client_config_t websocket_config = {0};
    esp_websocket_client_handle_t client;
    int written;
    int64_t started_at;
    int state;
    if (context == NULL || !context->configured ||
        realtime_url == NULL || subprotocol == NULL ||
        (strcmp(realtime_url, ONESAY_PLATFORM_REALTIME_CUSTOM) != 0 &&
            strcmp(realtime_url, ONESAY_PLATFORM_REALTIME_PRODUCTION) != 0) ||
        strcmp(subprotocol, ONESAY_ESP32_REALTIME_SUBPROTOCOL) != 0 || !valid_ticket(ticket, ticket_length)) {
        return ONESAY_ERR_INVALID_ARG;
    }
    if (atomic_load_explicit(&context->closing, memory_order_acquire)) return ONESAY_ERR_WIFI_UNAVAILABLE;
    if (context->client_handle != NULL) {
        if (atomic_load_explicit(&context->connection_state, memory_order_acquire) != ONESAY_WEBSOCKET_FAILED ||
            !onesay_reconnect_allowed(connection_error(context), 0U) ||
            atomic_load_explicit(&context->read_index, memory_order_acquire) !=
                atomic_load_explicit(&context->write_index, memory_order_acquire)) return ONESAY_ERR_INVALID_ARG;
        // Caller requested resume after draining queued control events.
        const onesay_err_t released = release_client(context, false);
        if (released != ONESAY_OK) return released;
    }
    written = snprintf(context->uri, sizeof(context->uri), "%s?ticket=%.*s", realtime_url, (int)ticket_length, ticket);
    if (written < 0 || (size_t)written >= sizeof(context->uri)) {
        secure_zero(context->uri, sizeof(context->uri));
        return ONESAY_ERR_INVALID_ARG;
    }
    websocket_config.uri = context->uri;
    websocket_config.disable_auto_reconnect = true;
    websocket_config.subprotocol = subprotocol;
    websocket_config.user_context = context;
    websocket_config.buffer_size = (int)ONESAY_ESP32_WEBSOCKET_CONTROL_BYTES;
    websocket_config.task_stack = (int)ONESAY_ESP32_WEBSOCKET_TASK_STACK_BYTES;
    websocket_config.network_timeout_ms = (int)context->config.network_timeout_ms;
    websocket_config.cert_pem = context->config.server_certificate;
    websocket_config.cert_len = context->config.server_certificate_length;
    websocket_config.crt_bundle_attach = (esp_err_t (*)(void *))context->config.certificate_bundle_attach;
    websocket_config.skip_cert_common_name_check = false;
    client = esp_websocket_client_init(&websocket_config);
    secure_zero(context->uri, sizeof(context->uri));
    if (client == NULL) return ONESAY_ERR_NO_MEMORY;
    context->client_handle = client;
    if (esp_websocket_register_events(client, WEBSOCKET_EVENT_ANY, websocket_event_handler, context) != ESP_OK) {
        release_client(context, false);
        return ONESAY_ERR_WIFI_UNAVAILABLE;
    }
    atomic_store_explicit(&context->terminal_error, ONESAY_OK, memory_order_release);
    atomic_store_explicit(&context->drain_policy_close, false, memory_order_release);
    atomic_store_explicit(&context->protocol_policy_close, false, memory_order_release);
    atomic_store_explicit(&context->connection_state, ONESAY_WEBSOCKET_CONNECTING, memory_order_release);
    atomic_store_explicit(&context->connection_established, false, memory_order_release);
    if (esp_websocket_client_start(client) != ESP_OK) {
        release_client(context, false);
        return ONESAY_ERR_WIFI_UNAVAILABLE;
    }
    started_at = esp_timer_get_time();
    do {
        state = atomic_load_explicit(&context->connection_state, memory_order_acquire);
        if (state != ONESAY_WEBSOCKET_CONNECTING) break;
        vTaskDelay(pdMS_TO_TICKS(10U));
    } while ((uint64_t)(esp_timer_get_time() - started_at) < (uint64_t)context->config.connect_timeout_ms * 1000U);
    state = atomic_load_explicit(&context->connection_state, memory_order_acquire);
    if (state != ONESAY_WEBSOCKET_CONNECTED) {
        const onesay_err_t terminal = (onesay_err_t)atomic_load_explicit(&context->terminal_error, memory_order_acquire);
        const onesay_err_t error = connection_error(context);
        // A fast peer can handshake, enqueue its canonical rejection and close
        // before this task resumes. Preserve only an established connection's
        // drainable queue so the client sees that rejection before retrying.
        const bool queued = atomic_load_explicit(&context->read_index, memory_order_acquire) !=
            atomic_load_explicit(&context->write_index, memory_order_acquire);
        const bool drainable = terminal == ONESAY_ERR_WIFI_UNAVAILABLE ||
            (policy_close_error(terminal) && atomic_load_explicit(&context->drain_policy_close, memory_order_acquire));
        if (!atomic_load_explicit(&context->connection_established, memory_order_acquire) || !queued || !drainable) {
            release_client(context, false);
            return error == ONESAY_OK ? ONESAY_ERR_WIFI_UNAVAILABLE : error;
        }
    }
    context->connected = true;
    context->last_ping_us = esp_timer_get_time();
    return ONESAY_OK;
}

static onesay_err_t send_text(
    onesay_esp32_websocket_context_t *context,
    const char *type,
    const char *data,
    const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length
) {
    char timestamp[40];
    char message[ONESAY_ESP32_WEBSOCKET_CONTROL_BYTES + 1U];
    int length;
    int sent;
    onesay_err_t result;
    onesay_delegation_selector_t selector;
    char selection[64] = {0};
    char original_id[129];
    if (!onesay_valid_message_id(message_id, message_id_length)) return ONESAY_ERR_INVALID_ARG;
    memcpy(original_id, message_id, message_id_length);
    original_id[message_id_length] = '\0';
    if (!onesay_delegation_prepare_execution_selection("realtime", 8U, type, strlen(type),
        delegation_id, delegation_id_length, &selector, sizeof(selector))) return ONESAY_ERR_INVALID_ARG;
    if (selector.delegation_id[0] != '\0') {
        const int count = snprintf(selection, sizeof(selection), ",\"%s\":\"%s\"",
            ONESAY_DELEGATION_EXECUTION_FIELD, selector.delegation_id);
        if (count < 0 || (size_t)count >= sizeof(selection)) return ONESAY_ERR_BUFFER_OVERFLOW;
    }
    if (context == NULL || !context->connected || context->client_handle == NULL) return ONESAY_ERR_WIFI_UNAVAILABLE;
    if (atomic_load_explicit(&context->closing, memory_order_acquire)) return ONESAY_ERR_WIFI_UNAVAILABLE;
    result = connection_error(context);
    if (result != ONESAY_OK) return result;
    memset(timestamp, 0, sizeof(timestamp));
    result = context->config.now(context->config.now_context, timestamp, sizeof(timestamp));
    if (result != ONESAY_OK || !valid_timestamp(timestamp)) return result == ONESAY_OK ? ONESAY_ERR_PROTOCOL : result;
    length = snprintf(
        message,
        sizeof(message),
        "{\"v\":\"1\",\"type\":\"%s\",\"id\":\"%s\",\"sent_at\":\"%s\"%s,\"data\":%s}",
        type,
        original_id,
        timestamp,
        selection,
        data
    );
    secure_zero(timestamp, sizeof(timestamp));
    if (length < 0 || (size_t)length > ONESAY_ESP32_WEBSOCKET_CONTROL_BYTES) {
        secure_zero(message, sizeof(message));
        return ONESAY_ERR_BUFFER_OVERFLOW;
    }
    sent = esp_websocket_client_send_text(
        (esp_websocket_client_handle_t)context->client_handle,
        message,
        length,
        pdMS_TO_TICKS(context->config.write_timeout_ms)
    );
    secure_zero(message, (size_t)length);
    return sent == length ? ONESAY_OK : ONESAY_ERR_WIFI_UNAVAILABLE;
}

/* The protocol heartbeat: one ping every registered interval, whatever else is
 * sent (audio never refreshes the participant lease). A failed write also waits
 * one interval, so poll never retries a blocked write; the transport's own
 * connection state reports it, and the poll result never changes. */
static void send_heartbeat_if_due(onesay_esp32_websocket_context_t *context) {
    char message_id[24];
    char data[48];
    int id_length;
    int data_length;
    const int64_t now_us = esp_timer_get_time();
    if (!context->connected || context->client_handle == NULL || now_us < context->last_ping_us ||
        (uint64_t)(now_us - context->last_ping_us) < (uint64_t)ONESAY_ESP32_WEBSOCKET_HEARTBEAT_MS * 1000U) return;
    context->last_ping_us = now_us;
    context->heartbeat_count++;
    id_length = snprintf(message_id, sizeof(message_id), "msg_hb%lx", (unsigned long)context->heartbeat_count);
    data_length = snprintf(data, sizeof(data), "{\"client_monotonic_ms\":%llu}", (unsigned long long)(now_us / 1000));
    if (id_length <= 0 || (size_t)id_length >= sizeof(message_id) || data_length <= 0 || (size_t)data_length >= sizeof(data)) return;
    (void)send_text(context, "ping", data, message_id, (size_t)id_length, NULL, 0U);
}

/* Reuse the canonical bounded UTF-8/JSON string encoder. No second serializer
 * or general-purpose public control sender is introduced. */
typedef struct { char *data; size_t capacity; size_t used; } control_body_t;
static bool append_control_body(void *opaque, const char *bytes, size_t length) {
    control_body_t *body = opaque;
    if (body->used >= body->capacity || length >= body->capacity - body->used) return false;
    memcpy(body->data + body->used, bytes, length);
    body->used += length;
    body->data[body->used] = '\0';
    return true;
}

onesay_err_t onesay_esp32_websocket_join_room(onesay_esp32_websocket_context_t *context,
    const char *display_name, size_t display_name_length,
    const char *message_id, size_t message_id_length) {
    char data[800] = {0};
    control_body_t body = {data, sizeof(data), 0U};
    cc_writer writer = {&body, append_control_body};
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    if (display_name == NULL || display_name_length > 128U ||
        memchr(display_name, '\0', display_name_length) != NULL) return result;
    if (cc_put(&writer, "{\"display_name\":", 16U) &&
        cc_string_span(&writer, display_name, display_name_length) && cc_put(&writer, "}", 1U))
        result = send_text(context, "room.join", data, message_id, message_id_length, NULL, 0U);
    secure_zero(data, sizeof(data));
    return result;
}

onesay_err_t onesay_esp32_websocket_create_dictation_task(onesay_esp32_websocket_context_t *context,
    const onesay_esp32_dictation_task_input_t *input,
    const char *message_id, size_t message_id_length) {
    char data[640] = {0};
    control_body_t body = {data, sizeof(data), 0U};
    cc_writer writer = {&body, append_control_body};
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    size_t language_length;
    if (input == NULL || memchr(input->input_id, '\0', sizeof(input->input_id)) == NULL ||
        memchr(input->signal_stream_id, '\0', sizeof(input->signal_stream_id)) == NULL ||
        !onesay_json_valid_resource_id(input->input_id, "tin_") ||
        !onesay_json_valid_resource_id(input->signal_stream_id, "sig_") ||
        !cc_length(input->language, sizeof(input->language), &language_length)) return result;
    const char *language = language_length == 0U ? "auto" : input->language;
    if (language_length == 0U) language_length = 4U;
    const int length = snprintf(data, sizeof(data),
        "{\"profile\":\"dictation.v1\",\"inputs\":[{\"id\":\"%s\",\"ordinal\":0,\"role\":\"primary\","
        "\"kind\":\"signal_stream\",\"signal_stream_id\":\"%s\"}],\"config\":{\"language\":",
        input->input_id, input->signal_stream_id);
    if (length > 0 && (size_t)length < sizeof(data)) {
        body.used = (size_t)length;
        static const char suffix[] = ",\"formatting\":\"natural\",\"punctuation\":\"auto\"}}";
        if (cc_string_span(&writer, language, language_length) && cc_put(&writer, suffix, sizeof(suffix) - 1U))
            result = send_text(context, "task.create", data, message_id, message_id_length, NULL, 0U);
    }
    secure_zero(data, sizeof(data));
    return result;
}

static onesay_err_t signal_open(
    void *opaque_context,
    const onesay_dictation_binding_t *binding,
    const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length
) {
    onesay_esp32_websocket_context_t *context = (onesay_esp32_websocket_context_t *)opaque_context;
    char data[512];
    int length;
    onesay_err_t result;
    if (context == NULL || binding == NULL ||
        memchr(binding->source_id, '\0', sizeof(binding->source_id)) == NULL ||
        !onesay_json_valid_resource_id(binding->source_id, "src_")) return ONESAY_ERR_INVALID_ARG;
    if (atomic_load_explicit(&context->closing, memory_order_acquire)) return ONESAY_ERR_WIFI_UNAVAILABLE;
    length = snprintf(
        data,
        sizeof(data),
        "{\"kind\":\"audio\",\"source_id\":\"%s\",\"format\":{\"codec\":\"pcm_s16le\",\"sample_rate\":16000,\"channels\":1},\"client_signal_stream_id\":\"esp32-microphone\"}",
        binding->source_id
    );
    if (length < 0 || (size_t)length >= sizeof(data)) return ONESAY_ERR_BUFFER_OVERFLOW;
    result = send_text(context, "signal.open", data, message_id, message_id_length, delegation_id, delegation_id_length);
    if (result == ONESAY_OK) {
        context->has_audio_frame = false;
        context->last_audio_sequence = 0U;
        context->final_audio_sample_count = 0U;
    }
    secure_zero(data, (size_t)length);
    return result;
}

onesay_err_t onesay_esp32_websocket_cancel_task(onesay_esp32_websocket_context_t *context,
    const onesay_action_task_cancel_input_t *input, const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length) {
    char data[96];
    if (input == NULL || memchr(input->task_id, '\0', sizeof(input->task_id)) == NULL ||
        !onesay_json_valid_resource_id(input->task_id, "task_")) return ONESAY_ERR_INVALID_ARG;
    const int length = snprintf(data, sizeof(data), "{\"task_id\":\"%s\"}", input->task_id);
    if (length < 0 || (size_t)length >= sizeof(data)) return ONESAY_ERR_BUFFER_OVERFLOW;
    const onesay_err_t result = send_text(context, "task.cancel", data, message_id, message_id_length, delegation_id, delegation_id_length);
    secure_zero(data, sizeof(data));
    return result;
}

static onesay_err_t send_binary(
    void *opaque_context,
    const uint8_t *frame,
    size_t frame_length
) {
    onesay_esp32_websocket_context_t *context = (onesay_esp32_websocket_context_t *)opaque_context;
    uint32_t sequence;
    uint64_t sample_start;
    uint32_t sample_count;
    uint32_t payload_bytes;
    uint16_t flags;
    int sent;
    onesay_err_t terminal;
    if (context == NULL || frame == NULL ||
        frame_length < ONESAY_OSAF_HEADER_BYTES || frame_length > ONESAY_MAX_FRAME_BYTES ||
        memcmp(frame, "OSAF", 4U) != 0 || frame[4] != 1U || frame[5] != 1U) return ONESAY_ERR_PROTOCOL;
    if (!context->connected || context->client_handle == NULL ||
        atomic_load_explicit(&context->closing, memory_order_acquire)) return ONESAY_ERR_WIFI_UNAVAILABLE;
    terminal = connection_error(context);
    if (terminal != ONESAY_OK) return terminal;
    sequence = read_u32_be(frame + 12U);
    flags = read_u16_be(frame + ONESAY_BINARY_AUDIO_OFFSET_FLAGS);
    if ((flags & (uint16_t)~ONESAY_BINARY_AUDIO_FLAGS_KNOWN_MASK) != 0U) return ONESAY_ERR_PROTOCOL;
    sample_start = read_u64_be(frame + 16U);
    sample_count = read_u32_be(frame + 24U);
    payload_bytes = read_u32_be(frame + 28U);
    if (sample_count == 0U || sample_count > ONESAY_MAX_AUDIO_FRAME_SAMPLES ||
        payload_bytes != sample_count * sizeof(int16_t) || frame_length != ONESAY_OSAF_HEADER_BYTES + payload_bytes ||
        sample_start > UINT64_MAX - sample_count) return ONESAY_ERR_PROTOCOL;
    if (!context->has_audio_frame) {
        if (sequence != 0U || sample_start != 0U) return ONESAY_ERR_PROTOCOL;
    } else if (sequence > context->last_audio_sequence) {
        if (sequence != context->last_audio_sequence + 1U || sample_start != context->final_audio_sample_count) {
            return ONESAY_ERR_PROTOCOL;
        }
    }
    sent = esp_websocket_client_send_bin(
        (esp_websocket_client_handle_t)context->client_handle,
        (const char *)frame,
        (int)frame_length,
        pdMS_TO_TICKS(context->config.write_timeout_ms)
    );
    if (sent != (int)frame_length) return ONESAY_ERR_WIFI_UNAVAILABLE;
    if (!context->has_audio_frame || sequence > context->last_audio_sequence) {
        context->has_audio_frame = true;
        context->last_audio_sequence = sequence;
        context->final_audio_sample_count = sample_start + sample_count;
    }
    return ONESAY_OK;
}

static onesay_err_t signal_end(
    void *opaque_context,
    const onesay_dictation_binding_t *binding,
    const char *message_id, size_t message_id_length
) {
    onesay_esp32_websocket_context_t *context = (onesay_esp32_websocket_context_t *)opaque_context;
    char data[384];
    int length;
    onesay_err_t result;
    if (context == NULL || binding == NULL || binding->signal_stream_id[0] == '\0' || !context->has_audio_frame) {
        return ONESAY_ERR_INVALID_ARG;
    }
    length = snprintf(
        data,
        sizeof(data),
        "{\"signal_stream_id\":\"%s\",\"final_sequence\":%" PRIu32 ",\"final_sample_count\":%" PRIu64 ",\"reason\":\"client_completed\"}",
        binding->signal_stream_id,
        context->last_audio_sequence,
        context->final_audio_sample_count
    );
    if (length < 0 || (size_t)length >= sizeof(data)) return ONESAY_ERR_BUFFER_OVERFLOW;
    result = send_text(context, "signal.end", data, message_id, message_id_length, NULL, 0U);
    secure_zero(data, (size_t)length);
    return result;
}

static onesay_err_t close_transport(void *opaque_context) {
    onesay_esp32_websocket_context_t *context = (onesay_esp32_websocket_context_t *)opaque_context;
    if (context == NULL || !context->configured || context->client_handle == NULL) return ONESAY_ERR_INVALID_ARG;
    return release_client(context, true);
}

onesay_transport_t onesay_esp32_websocket_transport(onesay_esp32_websocket_context_t *context) {
    onesay_transport_t transport = {0};
    transport.context = context;
    transport.connect = connect_transport;
    transport.signal_open = signal_open;
    transport.send_binary = send_binary;
    transport.signal_end = signal_end;
    transport.close = close_transport;
    return transport;
}

onesay_err_t onesay_esp32_websocket_poll(
    onesay_esp32_websocket_context_t *context,
    size_t max_messages,
    size_t *processed
) {
    uint32_t read_index;
    uint32_t write_index;
    size_t count = 0U;
    onesay_err_t terminal;
    onesay_err_t result;
    if (context == NULL || !context->configured || max_messages == 0U || processed == NULL) {
        return ONESAY_ERR_INVALID_ARG;
    }
    *processed = 0U;
    if (atomic_load_explicit(&context->closing, memory_order_acquire)) return ONESAY_ERR_WIFI_UNAVAILABLE;
    terminal = (onesay_err_t)atomic_load_explicit(&context->terminal_error, memory_order_acquire);
    if (terminal != ONESAY_OK && terminal != ONESAY_ERR_WIFI_UNAVAILABLE &&
        !(policy_close_error(terminal) && atomic_load_explicit(&context->drain_policy_close, memory_order_acquire))) return terminal;
    read_index = (uint32_t)atomic_load_explicit(&context->read_index, memory_order_relaxed);
    write_index = (uint32_t)atomic_load_explicit(&context->write_index, memory_order_acquire);
    while (read_index != write_index && count < max_messages) {
        const size_t slot = read_index % ONESAY_ESP32_WEBSOCKET_QUEUE_SLOTS;
        result = context->config.on_text_message(
            context->config.text_message_context,
            context->message_slots[slot],
            context->message_lengths[slot]
        );
        secure_zero(context->message_slots[slot], context->message_lengths[slot] + 1U);
        context->message_lengths[slot] = 0U;
        read_index++;
        atomic_store_explicit(&context->read_index, read_index, memory_order_release);
        count++;
        if (result != ONESAY_OK) {
            atomic_store_explicit(&context->drain_policy_close, false, memory_order_release);
            set_terminal_error(context, result);
            *processed = count;
            return result;
        }
    }
    *processed = count;
    terminal = connection_error(context);
    if (terminal == ONESAY_OK) send_heartbeat_if_due(context);
    if (read_index == atomic_load_explicit(&context->write_index, memory_order_acquire)) {
        atomic_store_explicit(&context->drain_policy_close, false, memory_order_release);
        return terminal;
    }
    return ONESAY_OK;
}
