#ifndef ONESAY_CLIENT_H
#define ONESAY_CLIENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "onesay_esp32_contract.h"
#include "onesay_esp32_endpoints.h"
#include "onesay_spec_meta.h"
#include "onesay_control_contract.h"

#define ONESAY_DEFAULT_REPLAY_SLOTS 75U
#define ONESAY_MAX_REPLAY_SLOTS 75U
#define ONESAY_MAX_EVENT_SLOTS 16U
#define ONESAY_MAX_FRAME_BYTES 1312U
#define ONESAY_MAX_RESOURCE_ID_BYTES 40U
#define ONESAY_MAX_DEVICE_SECRET_BYTES ONESAY_CONTROL_DEVICE_SECRET_MAX_LENGTH
#define ONESAY_MAX_TICKET_BYTES 1024U
#define ONESAY_MAX_RESUME_TOKEN_BYTES 513U
#define ONESAY_MAX_EVENT_CONTENT_BYTES 2048U
#define ONESAY_MAX_AUDIO_FRAME_SAMPLES 640U

typedef struct {
    uint32_t sequence;
    size_t length;
    uint8_t bytes[ONESAY_MAX_FRAME_BYTES];
} onesay_replay_slot_t;

typedef struct {
    onesay_replay_slot_t *slots;
    size_t capacity;
    size_t head;
    size_t count;
    bool has_last_sequence;
    uint32_t last_sequence;
} onesay_replay_buffer_t;

/* ONESAY_ENVIRONMENT_PRODUCTION is 0, so a zero-initialised onesay_client_config_t uses Production. A breaking change: before it,
 * 0 named the other value, and code that relied on a zero environment for it now names that value explicitly. */
typedef enum {
    ONESAY_ENVIRONMENT_PRODUCTION = 0,
    ONESAY_ENVIRONMENT_CUSTOM = 1,
} onesay_environment_t;

typedef enum {
    ONESAY_CLIENT_DISCONNECTED = 0,
    ONESAY_CLIENT_READY,
    ONESAY_CLIENT_SIGNAL_OPENING,
    ONESAY_CLIENT_RECORDING,
    ONESAY_CLIENT_FINALIZING,
    ONESAY_CLIENT_COMPLETED,
    ONESAY_CLIENT_FAILED,
} onesay_client_state_t;

typedef enum {
    ONESAY_EVENT_CONNECTION_WELCOME = 0,
    ONESAY_EVENT_CONNECTION_RESUMED,
    ONESAY_EVENT_CONNECTION_RESUME_REJECTED,
    ONESAY_EVENT_CONNECTION_CLOSING,
    ONESAY_EVENT_ROOM_JOINED,
    ONESAY_EVENT_ROOM_LEFT,
    ONESAY_EVENT_PARTICIPANT_JOINED,
    ONESAY_EVENT_PARTICIPANT_LEFT,
    ONESAY_EVENT_SIGNAL_OPENED,
    ONESAY_EVENT_AUDIO_ACK,
    ONESAY_EVENT_SIGNAL_ENDED,
    ONESAY_EVENT_SIGNAL_FAILED,
    ONESAY_EVENT_TASK_CREATED,
    ONESAY_EVENT_TASK_STARTED,
    ONESAY_EVENT_ARTIFACT_DELTA,
    ONESAY_EVENT_ARTIFACT_FINALIZED,
    ONESAY_EVENT_TASK_COMPLETED,
    ONESAY_EVENT_TASK_FAILED,
    ONESAY_EVENT_TASK_CANCELLED,
    ONESAY_EVENT_PONG,
    ONESAY_EVENT_ERROR,
} onesay_event_type_t;

typedef enum {
    ONESAY_TASK_CHECKPOINT_NONE = 0,
    ONESAY_TASK_CHECKPOINT_WAITING_INPUT,
    ONESAY_TASK_CHECKPOINT_RUNNING,
    ONESAY_TASK_CHECKPOINT_FINALIZING,
    ONESAY_TASK_CHECKPOINT_COMPLETED,
    ONESAY_TASK_CHECKPOINT_FAILED,
    ONESAY_TASK_CHECKPOINT_CANCELLED,
    ONESAY_TASK_CHECKPOINT_EXPIRED,
} onesay_task_checkpoint_t;

typedef struct {
    // Bootstrap supplies only source_id and room_id. Remaining fields stay zero
    // until the corresponding validated server event allocates their identity.
    char source_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char room_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char participant_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char publication_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char signal_stream_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char task_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char artifact_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    uint32_t stream_handle;
} onesay_dictation_binding_t;

typedef struct {
    onesay_event_type_t type;
    uint64_t event_sequence;
    char connection_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char project_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char environment_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char principal_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char room_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char participant_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char publication_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char signal_stream_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char task_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char artifact_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    uint32_t stream_handle;
    uint32_t contiguous_sequence;
    uint64_t contiguous_sample;
    uint64_t artifact_revision;
    bool ack_available;
    bool has_signal_checkpoint;
    bool has_task_checkpoint;
    onesay_task_checkpoint_t task_checkpoint;
    /* An error, task.failed, signal.failed or connection.resume_rejected event: error is the code's class, content holds the exact
     * server code, and retryable is the event's own member or, for a task.failed or signal.failed, the error registry's. Money
     * exhaustion (budget_exceeded) and quota_exceeded arrive as ONESAY_ERR_INVALID_ARG with retryable false: tell them by content, as
     * from a Control call. ONESAY_ERR_RATE_LIMITED is a retryable quota or rate code. A code this SDK version does not list arrives as
     * ONESAY_ERR_INVALID_ARG. */
    onesay_err_t error;
    bool retryable;
    char resume_token[ONESAY_MAX_RESUME_TOKEN_BYTES];
    size_t resume_token_length;
    size_t content_length;
    char content[ONESAY_MAX_EVENT_CONTENT_BYTES + 1U];
} onesay_event_t;

typedef onesay_err_t (*onesay_credential_load_fn)(
    void *context,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_length
);
typedef onesay_err_t (*onesay_credential_erase_fn)(void *context);

typedef struct {
    void *context;
    onesay_credential_load_fn load;
    onesay_credential_erase_fn erase;
} onesay_credential_store_t;

typedef onesay_err_t (*onesay_bootstrap_fn)(
    void *context,
    onesay_environment_t environment,
    const uint8_t *device_secret,
    size_t device_secret_length,
    onesay_dictation_binding_t *binding,
    char *ticket,
    size_t ticket_capacity,
    size_t *ticket_length
);

typedef struct {
    void *context;
    onesay_bootstrap_fn exchange_and_prepare;
    onesay_err_t (*exchange_resume)(
        void *context,
        onesay_environment_t environment,
        const uint8_t *device_secret,
        size_t device_secret_length,
        const onesay_dictation_binding_t *binding,
        const char *resume_token,
        size_t resume_token_length,
        char *ticket,
        size_t ticket_capacity,
        size_t *ticket_length
    );
} onesay_control_plane_t;

typedef onesay_err_t (*onesay_transport_connect_fn)(
    void *context,
    const char *realtime_url,
    const char *subprotocol,
    const char *ticket,
    size_t ticket_length
);
typedef onesay_err_t (*onesay_transport_signal_fn)(
    void *context,
    const onesay_dictation_binding_t *binding,
    const char *message_id, size_t message_id_length
);
typedef onesay_err_t (*onesay_transport_signal_open_fn)(
    void *context, const onesay_dictation_binding_t *binding,
    const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length
);
/* Synchronous borrowed frame: copy within this call if the transport retains
 * bytes. The pointer is invalid after return, including an error return. */
typedef onesay_err_t (*onesay_transport_binary_fn)(
    void *context,
    const uint8_t *frame,
    size_t frame_length
);
typedef onesay_err_t (*onesay_transport_close_fn)(void *context);

typedef struct {
    void *context;
    onesay_transport_connect_fn connect;
    onesay_transport_signal_open_fn signal_open;
    onesay_transport_binary_fn send_binary;
    onesay_transport_signal_fn signal_end;
    onesay_transport_close_fn close;
} onesay_transport_t;

typedef onesay_err_t (*onesay_reconnect_wait_fn)(void *context, uint32_t delay_ms);

struct onesay_client;
/* Runs synchronously on the caller of dispatch, never on an SDK-owned thread.
 * event and its content are borrowed until this callback returns; the queue
 * slot is then erased/reused. Copy needed fields into caller-owned bounded
 * storage. Client-mutating calls, nested dispatch and deinit are not permitted
 * during this callback. */
typedef void (*onesay_event_handler_fn)(
    struct onesay_client *client,
    const onesay_event_t *event,
    void *user_data
);

typedef struct {
    onesay_environment_t environment;
    onesay_credential_store_t credential_store;
    onesay_control_plane_t control_plane;
    onesay_transport_t transport;
    onesay_reconnect_wait_fn reconnect_wait;
    void *reconnect_wait_context;
    onesay_event_handler_fn event_handler;
    void *event_user_data;
} onesay_client_config_t;

typedef struct onesay_client {
    onesay_client_config_t config;
    onesay_client_state_t state;
    onesay_dictation_binding_t binding;
    onesay_replay_buffer_t replay;
    onesay_event_t *event_slots;
    size_t event_capacity;
    size_t event_head;
    size_t event_count;
    uint32_t next_sequence;
    uint64_t next_sample_start;
    uint32_t last_ack_sequence;
    uint64_t last_ack_sample;
    uint64_t last_event_sequence;
    uint64_t last_artifact_revision;
    uint64_t audio_buffer_high_water_samples;
    uint32_t reconnect_count;
    char resume_token[ONESAY_MAX_RESUME_TOKEN_BYTES];
    size_t resume_token_length;
    bool has_ack_checkpoint;
    bool has_event_sequence;
    bool connection_welcomed;
    bool room_joined;
    bool participant_active;
    bool task_created;
    bool artifact_finalized;
    bool task_completed;
    bool reconnecting;
    bool dispatching;
    bool initialized;
} onesay_client_t;

onesay_err_t onesay_encode_audio_frame(
    uint8_t *output,
    size_t output_capacity,
    uint32_t stream_handle,
    uint32_t sequence,
    uint64_t sample_start,
    uint16_t flags,
    const uint8_t *pcm_s16le,
    uint32_t sample_count,
    size_t *output_length
);

onesay_err_t onesay_replay_init(
    onesay_replay_buffer_t *buffer,
    onesay_replay_slot_t *slots,
    size_t capacity
);
onesay_err_t onesay_replay_push(
    onesay_replay_buffer_t *buffer,
    uint32_t sequence,
    const uint8_t *frame,
    size_t frame_length
);
onesay_err_t onesay_replay_ack(
    onesay_replay_buffer_t *buffer,
    uint32_t contiguous_sequence
);
const onesay_replay_slot_t *onesay_replay_at(
    const onesay_replay_buffer_t *buffer,
    size_t index
);

bool onesay_reconnect_allowed(onesay_err_t reason, uint32_t attempt);
uint32_t onesay_reconnect_delay_ms(uint32_t attempt, uint32_t jitter_seed);

/* The application serializes all client calls. The config value is copied,
 * but its contexts and callback dependencies are not owned by the SDK.
 * Keep client, replay_slots, event_slots and those dependencies alive until
 * all live transport resources are released and deinit completes. Capacity is fixed;
 * this API never allocates or frees caller storage. */
onesay_err_t onesay_client_init(
    onesay_client_t *client,
    const onesay_client_config_t *config,
    onesay_replay_slot_t *replay_slots,
    size_t replay_capacity,
    onesay_event_t *event_slots,
    size_t event_capacity
);
onesay_err_t onesay_client_connect(onesay_client_t *client);
/* Choose a unique counted message ID before Consent and reuse it for the same
 * original operation. Optional untrusted delegation selection: NULL/0 is absent.
 * Both identifiers are borrowed only during this call, never retained for resume. */
onesay_err_t onesay_client_start_dictation(onesay_client_t *client,
    const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length);
/* Borrow canonical 16 kHz mono PCM s16le only for this synchronous call; the
 * caller may overwrite/release it after return. Accepted frames are copied
 * into replay storage before transport send. A transport error can therefore
 * leave an accepted frame queued: do not re-enqueue the same audio as a new
 * frame solely because the return value is non-OK. Explicit replay/resume uses
 * the retained frame and sample cursor; only validated ACK advances release.
 * Rejection before admission leaves that caller frame outside replay storage. */
onesay_err_t onesay_client_write_audio(
    onesay_client_t *client,
    const int16_t *pcm_s16le,
    uint32_t sample_count
);
onesay_err_t onesay_client_replay_unacked(onesay_client_t *client);
onesay_err_t onesay_client_reconnect(onesay_client_t *client, onesay_err_t reason, uint32_t jitter_seed);
onesay_err_t onesay_client_end_signal(onesay_client_t *client,
    const char *message_id, size_t message_id_length);
/* event is borrowed for this call. A delivered event is copied into the fixed
 * event queue; changing the input after return does not change queued output. */
onesay_err_t onesay_client_accept_event(onesay_client_t *client, const onesay_event_t *event);
/* Delivers at most max_events on this caller's thread; each callback borrows
 * its queue slot only until return. Undelivered events remain queued. */
onesay_err_t onesay_client_dispatch(onesay_client_t *client, size_t max_events, size_t *dispatched);
/* The normal connected path closes the configured transport. A failed close
 * retains ownership: keep contexts/storage alive and explicitly retry close.
 * This call rejects an already DISCONNECTED client; that state alone does not
 * prove transport handles were released (for example after connection.closing).
 * In that case the owner must release any remaining resources through the
 * configured transport before deinit. Never-created resources need no close. */
onesay_err_t onesay_client_disconnect(onesay_client_t *client);
onesay_err_t onesay_client_factory_reset(onesay_client_t *client);
/* Erases client and caller-provided replay/event slots, but does not close
 * transport handles, free storage, erase caller PCM or erase callback copies.
 * First release every live transport resource; use disconnect on the normal
 * connected path, or the configured transport's close when already disconnected.
 * The caller releases its own copied results. */
void onesay_client_deinit(onesay_client_t *client);

#endif
