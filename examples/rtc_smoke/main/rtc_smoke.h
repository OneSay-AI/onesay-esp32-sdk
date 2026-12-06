#ifndef ONESAY_RTC_SMOKE_EXAMPLE_H
#define ONESAY_RTC_SMOKE_EXAMPLE_H

#include <stdatomic.h>

#include "onesay_esp32_rtc.h"
#include "voice_button.h"

/* Application example storage and sequence, not a new SDK/media/transport
 * contract. It runs one check of the SDK on a device: Task through the
 * reused voice_button entrypoints, then RTC through the public RTC owner. */
#define ONESAY_RTC_SMOKE_SCHEMA_VERSION 1U
#define ONESAY_RTC_SMOKE_SAMPLE_RATE_HZ 16000U
#define ONESAY_RTC_SMOKE_TASK_FRAMES 25U /* 1 s of 40 ms synthetic Task frames */
#define ONESAY_RTC_SMOKE_TASK_TICKS 6000U /* voice_button app_main bound */
#define ONESAY_RTC_SMOKE_TICK_MS 10U
#define ONESAY_RTC_SMOKE_POLL_MS 100U
#define ONESAY_RTC_SMOKE_CONNECT_WAIT_MS 20000U
#define ONESAY_RTC_SMOKE_MEDIA_WAIT_MS 5000U
#define ONESAY_RTC_SMOKE_MIN_CAPTURE_SAMPLES 16000U /* 1 s pulled by the official pipeline */
#define ONESAY_RTC_SMOKE_CLOSE_ATTEMPTS 3U
#define ONESAY_RTC_SMOKE_CLOSE_RETRY_MS 100U
/* The capability report lives 300 s; an RTC phase this long after the Task connect publishes it again. */
#define ONESAY_RTC_SMOKE_REPORT_REFRESH_US 240000000ULL
#define ONESAY_RTC_SMOKE_SUMMARY_BYTES 2048U
#define ONESAY_RTC_SMOKE_SUMMARY_PREFIX "ONESAY_RTC_SMOKE "
/* The bound on the Task signal.open authorization wait, under the server's 45 s
 * connection timeout. */
#define ONESAY_RTC_SMOKE_AUTHORIZATION_WAIT_DEFAULT_MS 35000U
#define ONESAY_RTC_SMOKE_AUTHORIZATION_WAIT_MAX_MS 44000U

typedef enum {
    ONESAY_RTC_SMOKE_STEP_CONFIGURE = 0,
    ONESAY_RTC_SMOKE_STEP_CLOCK,
    ONESAY_RTC_SMOKE_STEP_TASK_INIT,
    ONESAY_RTC_SMOKE_STEP_TASK_CONNECT,
    ONESAY_RTC_SMOKE_STEP_TASK_STREAM,
    ONESAY_RTC_SMOKE_STEP_TASK_TERMINAL,
    ONESAY_RTC_SMOKE_STEP_TASK_RELEASE,
    ONESAY_RTC_SMOKE_STEP_RTC_BEARER,
    ONESAY_RTC_SMOKE_STEP_RTC_PREPARE,
    ONESAY_RTC_SMOKE_STEP_RTC_CONNECT_AUDIO,
    ONESAY_RTC_SMOKE_STEP_RTC_CONNECTED,
    ONESAY_RTC_SMOKE_STEP_RTC_CAPTURE,
    ONESAY_RTC_SMOKE_STEP_RTC_RENDER,
    ONESAY_RTC_SMOKE_STEP_RTC_PACKET_POLICY,
    ONESAY_RTC_SMOKE_STEP_RTC_PACKET_SEND,
    ONESAY_RTC_SMOKE_STEP_RTC_RELEASE,
    ONESAY_RTC_SMOKE_STEP_COUNT
} onesay_rtc_smoke_step_t;

typedef enum {
    ONESAY_RTC_SMOKE_NOT_RUN = 0,
    ONESAY_RTC_SMOKE_PASS,
    ONESAY_RTC_SMOKE_FAIL,
    /* Only render observation, when no authorized remote audio is declared and
     * no render open failure was reported. */
    ONESAY_RTC_SMOKE_SKIPPED,
} onesay_rtc_smoke_state_t;

typedef enum {
    ONESAY_RTC_SMOKE_HEAP_START = 0,
    ONESAY_RTC_SMOKE_HEAP_AFTER_TASK,
    ONESAY_RTC_SMOKE_HEAP_RTC_ACTIVE,
    ONESAY_RTC_SMOKE_HEAP_END,
    ONESAY_RTC_SMOKE_HEAP_POINTS
} onesay_rtc_smoke_heap_point_t;

typedef struct {
    uint32_t free_internal;
    uint32_t free_spiram;
    uint32_t minimum_free_internal;
    uint32_t largest_internal_block;
} onesay_rtc_smoke_heap_t;

/* Board-agnostic system services supplied by app_main.
 * wait and monotonic_us also run on official media threads: thread-safe and
 * bounded. Client clocks are never authority; your firmware sets trusted UTC. */
typedef struct {
    void *context;
    onesay_reconnect_wait_fn wait;
    uint64_t (*monotonic_us)(void *context);
    uint64_t (*now_unix_ms)(void *context);
    /* Task WebSocket RFC 3339 UTC when your firmware configuration leaves it NULL. */
    onesay_esp32_websocket_now_fn websocket_now;
    void (*heap)(void *context, onesay_rtc_smoke_heap_t *output);
    uint32_t (*stack_high_water_bytes)(void *context);
} onesay_rtc_smoke_port_t;

/* Your firmware's selection of the signal.open delegation for the real participant
 * (voice_button README: set config.delegation_id after room-joined, before signal.open). Write a NUL-free ID
 * into delegation_id and its length; ONESAY_OK with length 0 selects none, any other result ends the Task phase.
 * Wait_ms is the smoke's bound on your firmware's wait (authorization_wait_ms). */
typedef onesay_err_t (*onesay_rtc_smoke_select_delegation_fn)(void *context, const char *participant_id,
    size_t participant_id_length, uint32_t wait_ms, char *delegation_id, size_t capacity, size_t *length);

/* An optional firmware Task audio source, voice_button's read_audio contract: write at most
 * capacity 16 kHz mono s16le samples; zero samples with finished false means "not yet due" (the source paces itself);
 * finished true ends the input after these samples. Any other result than ONESAY_OK ends the Task phase. */
typedef onesay_err_t (*onesay_rtc_smoke_task_audio_fn)(void *context, int16_t *pcm, uint32_t capacity, uint32_t *samples,
    bool *finished);

typedef struct {
    /* Task phase: the existing voice_button configuration and callable flow.
     * The smoke replaces read_audio, board_context, wait and consume_result
     * with its paced synthetic producer and port wait; results stay in the
     * example's own copies, are never printed and are erased before close. */
    onesay_voice_button_config_t task;
    /* Non-NULL selects cancel: one fresh message ID sent after the real
     * task.created event and the first admitted frame. NULL selects final. */
    const char *task_cancel_message_id;
    size_t task_cancel_message_id_length;
    const char *task_cancel_delegation_id;
    size_t task_cancel_delegation_id_length;
    /* Optional; NULL keeps the flow unchanged. Called once on the application
     * thread after the step that dispatched room.joined and before the step that
     * sends signal.open. The smoke loop is paused meanwhile, so the callback bounds
     * its own wait below the server's connection timeout. */
    onesay_rtc_smoke_select_delegation_fn select_task_delegation;
    void *select_task_delegation_context;
    /* Optional; NULL keeps the 25 synthetic frames. Called from the smoke's own producer with
     * task_audio_context; task_stream then passes when the source reported finished after at least one frame. */
    onesay_rtc_smoke_task_audio_fn task_audio;
    void *task_audio_context;
    /* The bound passed as wait_ms to select_task_delegation; 0 selects the 35 s default; above 44 s the run fails
     * closed at configure (ONESAY_ERR_INVALID_ARG) before any network or callback. */
    uint32_t authorization_wait_ms;

    /* RTC phase: a separate Control owner, initialized only after Task release.
     * Its key callback returns the original key for createRTCConnection,
     * Consent-bound where a delegation applies. Audio connect and local packet
     * configuration make no Control request. */
    onesay_esp32_control_config_t rtc_control;
    /* Exactly one RTC bearer source; neither or both fails closed (AUTH).
     * load_rtc_bearer: a current short-lived Device/AppSession bearer from the
     * established authorization flow; never the long-lived Device secret or a
     * Platform, Provider or LiveKit secret. Loaded once, erased after release. */
    onesay_credential_load_fn load_rtc_bearer;
    void *rtc_bearer_context;
    /* Device credential chain over the public Control API: task.credentials
     * loads the Device secret once, it is sent only as the Authorization of
     * one exchangeDeviceAccessToken through onesay_esp32_control_request on
     * the RTC Control owner, then erased; only the short-lived Device access
     * token reaches the RTC owner. rtc_control's key callback returns a fresh
     * key for that exchange in each run (a replayed key replays the original
     * expiry). rtc_control must name the same environment, Device, Project
     * and Environment as task.control, or the step fails with AUTH before
     * the secret is loaded. The owner's Delegation/Consent and the Device's
     * delegated AppSession (rtc_connection.app_session_id) already exist;
     * nothing here creates them, and the store's erase (factory reset) is
     * never called. */
    bool rtc_bearer_from_device_credential;
    onesay_action_rtc_connection_create_input_t rtc_connection;
    const char *rtc_connection_delegation_id; /* NULL omits */
    char rtc_source_id[31];
    /* Your firmware's local packet configuration, installed after CONNECTED with no Control request (
     * the join token's canPublishData is the grant). */
    onesay_rtc_packet_config_t rtc_packet_config;
    const char *rtc_packet_topic; /* one of rtc_packet_config.topics */
    const char *rtc_packet_destination; /* a LiveKit participant identity; NULL sends to every participant of the Room */
    bool rtc_packet_reliable;
    /* Set only when an authorized peer publishes audio into this Room. */
    bool rtc_require_render;
} onesay_rtc_smoke_config_t;

/* Content-free result: states, SDK error numbers, counters and heap/stack
 * measurements only. No ID, endpoint, credential, ticket, PCM or transcript. */
typedef struct {
    onesay_rtc_smoke_state_t state[ONESAY_RTC_SMOKE_STEP_COUNT];
    onesay_err_t error[ONESAY_RTC_SMOKE_STEP_COUNT];
    onesay_rtc_smoke_heap_t heap[ONESAY_RTC_SMOKE_HEAP_POINTS];
    bool heap_measured[ONESAY_RTC_SMOKE_HEAP_POINTS];
    bool task_cancel_mode;
    uint32_t task_frames;
    bool task_completed;
    bool task_cancelled;
    bool task_final_available;
    bool rtc_state_observed;
    onesay_rtc_state_t rtc_state;
    uint32_t rtc_connect_ms;
    uint32_t capture_reads;
    uint32_t capture_samples;
    uint32_t capture_rejected;
    uint32_t render_opens;
    uint32_t render_frames;
    uint32_t render_rejected;
    uint32_t packet_bytes;
    uint32_t stack_high_water_bytes;
    bool retained;
    bool pass;
} onesay_rtc_smoke_summary_t;

/* Synthetic capture/render owners. Their callbacks run on official media
 * threads; counters are atomic and buffers are never retained. */
typedef struct {
    const onesay_rtc_smoke_port_t *port;
    atomic_bool cancelled;
    atomic_bool restart; /* start may run on another runtime thread */
    uint64_t anchor_us; /* capture thread only: real-time pacing origin */
    uint64_t paced; /* capture thread only: samples since anchor */
    uint64_t cursor; /* capture thread only: continuous ramp index */
    atomic_uint_fast32_t reads;
    atomic_uint_fast32_t samples;
    atomic_uint_fast32_t rejected;
} onesay_rtc_smoke_capture_t;

typedef struct {
    atomic_bool cancelled;
    atomic_uint_fast32_t opens;
    atomic_uint_fast32_t frames;
    atomic_uint_fast32_t rejected;
} onesay_rtc_smoke_render_t;

typedef enum {
    ONESAY_RTC_SMOKE_PHASE_NONE = 0,
    ONESAY_RTC_SMOKE_PHASE_TASK,
    ONESAY_RTC_SMOKE_PHASE_RTC,
} onesay_rtc_smoke_phase_t;

/* Zero-initialized static storage, used by one application thread. Phases
 * share storage: the Task owner is erased by its successful close before the
 * RTC Control owner is initialized there. A retained owner is never reused,
 * moved or freed; config and port dependencies then stay alive until
 * onesay_rtc_smoke_retry_release returns ONESAY_OK. */
typedef struct {
    onesay_rtc_smoke_config_t *config;
    onesay_rtc_smoke_port_t port;
    onesay_rtc_smoke_phase_t phase_owner;
    union {
        onesay_voice_button_t task;
        struct {
            onesay_esp32_control_context_t control;
            uint8_t bearer[ONESAY_CONTROL_ACCESS_TOKEN_BYTES];
            size_t bearer_length;
            /* Device-credential mode only; zero outside the exchange and report calls. */
            uint8_t device_secret[ONESAY_MAX_DEVICE_SECRET_BYTES];
        } rtc;
    } phase;
    onesay_esp32_rtc_t *session;
    onesay_rtc_smoke_capture_t capture;
    onesay_rtc_smoke_render_t render;
    uint64_t task_anchor_us;
    /* When the Task connect published the capability report (voice_button connect). */
    uint64_t report_published_us;
    /* The main stack's high-water mark right after task_connect (bytes): a minimum since task start, so it includes the
     * publish peak; your firmware stack monitor prints the running minimum. */
    uint32_t stack_after_task_connect_bytes;
    /* Your firmware source reported finished. */
    bool task_audio_finished;
    /* Your firmware-selected signal.open delegation; erased with the Task phase. */
    char task_delegation_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    bool task_delegation_selected;
    onesay_rtc_smoke_summary_t summary;
} onesay_rtc_smoke_t;

typedef onesay_err_t (*onesay_rtc_smoke_configure_fn)(onesay_rtc_smoke_config_t *config);

/* Runs the whole sequence once on the calling application thread, which must
 * not be an SDK/native/media callback. Returns ONESAY_OK only for a passing
 * smoke; summary records every step either way. config is zeroed, filled by
 * configure and then used as caller-owned storage through release. */
onesay_err_t onesay_rtc_smoke_run(onesay_rtc_smoke_t *smoke, onesay_rtc_smoke_configure_fn configure,
    onesay_rtc_smoke_config_t *config, const onesay_rtc_smoke_port_t *port);
/* Explicit bounded cleanup for a retained Task or RTC owner after run. */
onesay_err_t onesay_rtc_smoke_retry_release(onesay_rtc_smoke_t *smoke);
/* Writes one NUL-terminated "ONESAY_RTC_SMOKE {json}" line without newline. */
onesay_err_t onesay_rtc_smoke_format_summary(const onesay_rtc_smoke_summary_t *summary,
    char *output, size_t capacity, size_t *length);
/* Deterministic 16 kHz mono s16le ramp. */
int16_t onesay_rtc_smoke_sample(uint64_t index);
/* firmware hook: secure Device credential/bearer callbacks, IDs, trust and network.
 * The default returns ONESAY_ERR_AUTH before any Control or network activity. */
onesay_err_t onesay_rtc_smoke_configure(onesay_rtc_smoke_config_t *config);
/* Demonstration app_main storage: Your supervisory code may retry a retained
 * release after app_main returns. Serialize it with app_main. */
onesay_err_t onesay_rtc_smoke_retry_app_release(void);

#endif
