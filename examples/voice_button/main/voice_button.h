#ifndef ONESAY_VOICE_BUTTON_EXAMPLE_H
#define ONESAY_VOICE_BUTTON_EXAMPLE_H

#include "onesay_esp32_control.h"
#include "onesay_esp32_websocket.h"

/* Application example storage, not a new SDK/media/transport contract. */
#define ONESAY_VOICE_BUTTON_REPLAY_SLOTS 4U
#define ONESAY_VOICE_BUTTON_EVENT_SLOTS 8U

typedef struct {
    bool available;
    char task_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char signal_stream_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char artifact_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    uint64_t revision;
    size_t length;
    char text[ONESAY_MAX_EVENT_CONTENT_BYTES + 1U];
} onesay_voice_button_result_t;

typedef struct {
    onesay_esp32_control_config_t control;
    onesay_esp32_websocket_config_t websocket;
    onesay_credential_store_t credentials;
    const char *source_id;
    const char *room_id;
    /* Pick a unique message ID before any Consent for that original operation.
     * ID/selector strings and every callback dependency live through close. */
    const char *display_name;
    size_t display_name_length;
    const char *join_message_id;
    size_t join_message_id_length;
    const char *start_message_id;
    size_t start_message_id_length;
    const char *task_message_id;
    size_t task_message_id_length;
    /* Set input_id and optional language; signal_stream_id is filled only from
     * the real signal.opened binding, never from a client-proposed resource. */
    onesay_esp32_dictation_task_input_t task_input;
    const char *end_message_id;
    size_t end_message_id_length;
    const char *delegation_id;
    size_t delegation_id_length;
    void *board_context;
    /* Supply canonical 16kHz mono s16le into the caller-owned bounded buffer.
     * Zero samples + !finished means no input yet, never an implicit end.
     * No allocation/blocking wait; observe capacity and set both outputs. */
    onesay_err_t (*read_audio)(void *context, int16_t *pcm, uint32_t capacity,
        uint32_t *samples, bool *finished);
    /* Bounded yielding/backoff, also used by the SDK's existing reconnect. */
    onesay_reconnect_wait_fn wait;
    /* Optional app_main result sink. Borrowed until return; copy what is needed
     * and erase that firmware-owned copy independently. No client reentrancy. */
    void (*consume_result)(void *context, const onesay_voice_button_result_t *delta,
        const onesay_voice_button_result_t *final);
} onesay_voice_button_config_t;

/* Zero-initialize once, serialize all operations on one application thread,
 * and never move/reinitialize/free this object while active. Certificate,
 * credential and board contexts remain caller-owned. close erases all
 * example-owned result/PCM copies after releasing the native transport. */
typedef struct {
    onesay_voice_button_config_t config;
    onesay_esp32_control_context_t control;
    onesay_esp32_websocket_context_t websocket;
    onesay_client_t client;
    onesay_replay_slot_t replay[ONESAY_VOICE_BUTTON_REPLAY_SLOTS];
    onesay_event_t events[ONESAY_VOICE_BUTTON_EVENT_SLOTS];
    int16_t pcm[ONESAY_MAX_AUDIO_FRAME_SAMPLES];
    onesay_voice_button_result_t delta;
    onesay_voice_button_result_t final;
    onesay_err_t error;
    bool active;
    bool connect_attempted;
    bool join_requested;
    bool task_requested;
    bool input_finished;
    bool cancel_requested;
    bool completed;
    bool cancelled;
    bool server_error;
} onesay_voice_button_t;

onesay_err_t onesay_voice_button_init(onesay_voice_button_t *example,
    const onesay_voice_button_config_t *config);
onesay_err_t onesay_voice_button_connect(onesay_voice_button_t *example);
/* One bounded tick: at most one received message and one PCM frame. Pump
 * through the actual final/cancel event; send success is not completion.
 * An error stops capture until explicit SDK recovery or close. */
onesay_err_t onesay_voice_button_step(onesay_voice_button_t *example);
onesay_err_t onesay_voice_button_cancel(onesay_voice_button_t *example,
    const char *message_id, size_t message_id_length,
    const char *delegation_id, size_t delegation_id_length);
/* Explicit native-network recovery only; no retry of server policy errors.
 * SDK handles ticket renewal, checkpoint validation and retained PCM replay. */
onesay_err_t onesay_voice_button_reconnect(onesay_voice_button_t *example, uint32_t jitter_seed);
/* A failed close preserves live ownership; retry with the same object. */
onesay_err_t onesay_voice_button_close(onesay_voice_button_t *example);
void onesay_voice_button_clear_results(onesay_voice_button_t *example);
/* Optional board application hook, default AUTH until configured. */
onesay_err_t onesay_voice_button_configure(onesay_voice_button_config_t *config);
/* Your supervisory code can retry cleanup if bounded app_main retained a handle.
 * Serialize this with app_main; returns OK when nothing remains owned. */
onesay_err_t onesay_voice_button_retry_app_close(void);

#endif
