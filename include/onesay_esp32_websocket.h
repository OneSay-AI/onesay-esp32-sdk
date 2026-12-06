#ifndef ONESAY_ESP32_WEBSOCKET_H
#define ONESAY_ESP32_WEBSOCKET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>

#include "onesay_client.h"
#include "onesay_action_task_cancel_input.h"

#define ONESAY_ESP32_WEBSOCKET_URI_BYTES 1152U
#define ONESAY_ESP32_WEBSOCKET_CONTROL_BYTES 2048U
#define ONESAY_ESP32_WEBSOCKET_QUEUE_SLOTS 4U
#define ONESAY_ESP32_WEBSOCKET_DEFAULT_CONNECT_TIMEOUT_MS 10000U
#define ONESAY_ESP32_WEBSOCKET_DEFAULT_NETWORK_TIMEOUT_MS 10000U
#define ONESAY_ESP32_WEBSOCKET_DEFAULT_WRITE_TIMEOUT_MS 5000U
/* The registered protocol heartbeat (the welcome decoder enforces 15000 ms):
 * poll sends one ping every this long, whatever else is sent, since only ping
 * refreshes the participant lease (the realtime protocol's ping rule). */
#define ONESAY_ESP32_WEBSOCKET_HEARTBEAT_MS 15000U

typedef int (*onesay_esp32_tls_bundle_attach_fn)(void *configuration);
typedef onesay_err_t (*onesay_esp32_websocket_text_handler_fn)(
    void *context,
    const char *message,
    size_t message_length
);
typedef onesay_err_t (*onesay_esp32_websocket_now_fn)(
    void *context,
    char *output,
    size_t output_capacity
);

typedef struct {
    const char *server_certificate;
    size_t server_certificate_length;
    onesay_esp32_tls_bundle_attach_fn certificate_bundle_attach;
    uint32_t connect_timeout_ms;
    uint32_t network_timeout_ms;
    uint32_t write_timeout_ms;
    onesay_esp32_websocket_text_handler_fn on_text_message;
    void *text_message_context;
    onesay_esp32_websocket_now_fn now;
    void *now_context;
} onesay_esp32_websocket_config_t;

typedef struct {
    onesay_esp32_websocket_config_t config;
    void *client_handle;
    char uri[ONESAY_ESP32_WEBSOCKET_URI_BYTES];
    char receive_assembly[ONESAY_ESP32_WEBSOCKET_CONTROL_BYTES + 1U];
    size_t receive_assembly_length;
    size_t receive_frame_length;
    size_t receive_frame_offset;
    uint8_t receive_frame_opcode;
    bool receive_frame_fin;
    bool receive_frame_active;
    bool receive_message_active;
    uint8_t receive_control[125];
    char message_slots[ONESAY_ESP32_WEBSOCKET_QUEUE_SLOTS][ONESAY_ESP32_WEBSOCKET_CONTROL_BYTES + 1U];
    size_t message_lengths[ONESAY_ESP32_WEBSOCKET_QUEUE_SLOTS];
    atomic_uint_fast32_t write_index;
    atomic_uint_fast32_t read_index;
    atomic_int connection_state;
    atomic_bool connection_established;
    atomic_int terminal_error;
    atomic_bool drain_policy_close;
    // Known audio-policy closure is separate from hard parser/decoder failure.
    atomic_bool protocol_policy_close;
    uint32_t last_audio_sequence;
    uint64_t final_audio_sample_count;
    bool configured;
    bool connected;
    atomic_bool closing;
    bool has_audio_frame;
    /* Heartbeat state: the connect or the last ping attempt, and the ping
     * message-id counter. Audio and other controls never move it. */
    int64_t last_ping_us;
    uint32_t heartbeat_count;
} onesay_esp32_websocket_context_t;

onesay_esp32_websocket_config_t onesay_esp32_websocket_default_config(void);
// The application serializes transport calls. Keep this context and its callback
// dependencies alive until transport.close returns ONESAY_OK. A failed close
// retains the native handle; explicitly retry close before freeing or reinitializing.
onesay_err_t onesay_esp32_websocket_init(
    onesay_esp32_websocket_context_t *context,
    const onesay_esp32_websocket_config_t *config
);
onesay_transport_t onesay_esp32_websocket_transport(onesay_esp32_websocket_context_t *context);
/* Narrow facades for the existing Task wire commands. Send success is not a
 * room.joined/task.created acknowledgement. The server owns all authority;
 * these commands do not accept a delegation selector or raw JSON. */
onesay_err_t onesay_esp32_websocket_join_room(onesay_esp32_websocket_context_t *context,
    const char *display_name, size_t display_name_length,
    const char *message_id, size_t message_id_length);
typedef struct {
    char input_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char signal_stream_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char language[36]; /* Empty selects the canonical auto default. */
} onesay_esp32_dictation_task_input_t;
/* dictation.v1, one primary signal_stream input at ordinal 0, natural
 * formatting and auto punctuation. No Provider or ownership fields. */
onesay_err_t onesay_esp32_websocket_create_dictation_task(onesay_esp32_websocket_context_t *context,
    const onesay_esp32_dictation_task_input_t *input,
    const char *message_id, size_t message_id_length);
/* Canonical Task cancellation; selector is optional, per-call and untrusted.
 * Server current authority and lifecycle checks still decide execution. */
onesay_err_t onesay_esp32_websocket_cancel_task(onesay_esp32_websocket_context_t *context,
    const onesay_action_task_cancel_input_t *input, const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length);
// A completed handshake may close before connect returns. Connect preserves
// queued deliverable messages in that case; poll before sending or retrying.
// A terminal return may accompany processed messages. Dispatch any resulting
// client events before acting on the transport error; never infer a retry from
// a policy rejection.
onesay_err_t onesay_esp32_websocket_poll(
    onesay_esp32_websocket_context_t *context,
    size_t max_messages,
    size_t *processed
);

#endif
