#ifndef ONESAY_AGENT_CALL_EXAMPLE_H
#define ONESAY_AGENT_CALL_EXAMPLE_H

#include <stdatomic.h>

#include "onesay_esp32_rtc.h"

/* Application example storage and sequence, not a new
 * SDK, media or transport contract. A Device is the microphone and speaker of an AI Agent conversation that its owner Human
 * started: the Device joins the Room, publishes your microphone and renders the Agent's output, which LiveKit's own
 * subscription delivers under the join token's canSubscribe, through the public RTC owner. The Device never creates, stops or
 * authorizes an Agent execution. Board-neutral: your firmware supplies capture with echo cancellation, render, network, trusted UTC
 * and the bearer. */
#define ONESAY_AGENT_CALL_SCHEMA_VERSION 1U
#define ONESAY_AGENT_CALL_POLL_MS 100U
/* Long enough for a join the engine is still retrying (LiveKit's CONFIG_LK_MAX_RETRIES). */
#define ONESAY_AGENT_CALL_CONNECT_WAIT_MS 60000U
/* A call counts as working when the Agent's voice is rendered for more than 2 s, a barge-in stops it within 4 s. */
#define ONESAY_AGENT_CALL_MIN_RENDER_MS 2000U
#define ONESAY_AGENT_CALL_BARGE_IN_MAX_MS 4000U
/* No render write for this long ends a render run, and after a barge-in mark it means the Agent stopped. */
#define ONESAY_AGENT_CALL_QUIET_GAP_MS 300U
/* The example sets no time limit of its own: a call ends on the Agent's end, the server's close, LiveKit's end of the connection
 * (FAILED or DISCONNECTED, after LiveKit's own reconnect gives up), the button or a media failure; the service ends it when the money
 * runs out. There is no call time limit option. agent_idle_end_ms
 * is off at 0, the default.
 * LiveKit's RECONNECTING is its own bounded retry, so the call waits through it and goes on when
 * LiveKit is CONNECTED again, as LiveKit's own examples do. LiveKit's FAILED or DISCONNECTED is recorded as ended with LiveKit's
 * reason, or as disconnected when LiveKit gave none. While it reconnects, the button still ends the call; the
 * Agent-idle time is paused and counts again from the reconnect's end. */
/* The connection material and prepare live 60 s, so a 202 connection-renewal authorization wait is at most 35 s. */
#define ONESAY_AGENT_CALL_AUTHORIZATION_WAIT_DEFAULT_MS 35000U
#define ONESAY_AGENT_CALL_AUTHORIZATION_WAIT_MAX_MS 35000U
#define ONESAY_AGENT_CALL_CLOSE_ATTEMPTS 3U
#define ONESAY_AGENT_CALL_CLOSE_RETRY_MS 100U
/* A Room still being prepared (202): attempts in all, the first wait (the server's hint), and the most the contract advertises. */
#define ONESAY_AGENT_CALL_PREPARE_ATTEMPTS 6U
#define ONESAY_AGENT_CALL_PREPARE_RETRY_MS 1000U
#define ONESAY_AGENT_CALL_PREPARE_RETRY_MAX_MS 5000U
/* A device-initiated start after a 202 or a retryable 5xx, in the shape of LiveKit's
 * backoff_ms_for_attempt: attempts in all, the first wait without a server hint (it doubles, capped at
 * ONESAY_AGENT_CALL_PREPARE_RETRY_MAX_MS), and the most jitter added to each wait. The worst case of the eight waits is
 * 16.3 s without a hint, 22.75 s with a 250 ms hint and 40 s with a 5,000 ms hint, plus at most 0.8 s of jitter. */
#define ONESAY_AGENT_CALL_START_ATTEMPTS 9U
#define ONESAY_AGENT_CALL_START_RETRY_MS 100U
#define ONESAY_AGENT_CALL_START_JITTER_MS 100U
#define ONESAY_AGENT_CALL_SUMMARY_BYTES 2048U
#define ONESAY_AGENT_CALL_SUMMARY_PREFIX "ONESAY_AGENT_CALL "
/* The copyable line passed to the port's print_line. */
/* A device-initiated call's start, content-free: its time to the answer and its attempts. */
#define ONESAY_AGENT_CALL_START_PREFIX "ONESAY_AGENT_CALL_START "
/* The capability-report publish before a device-initiated start, content-free:
 * "report_ms=<ms> error=<onesay_err_t>" after a publish, or "cached age_s=<s>" when your firmware's cache reused one. */
#define ONESAY_AGENT_CALL_REPORT_PREFIX "ONESAY_AGENT_CALL_REPORT "
/* A successful publish is reused for this long (rtc_smoke's threshold; the report is fresh for 300 s). */
#define ONESAY_AGENT_CALL_REPORT_REUSE_MS 240000U

typedef enum {
    ONESAY_AGENT_CALL_STEP_CONFIGURE = 0,
    ONESAY_AGENT_CALL_STEP_BEARER,
    ONESAY_AGENT_CALL_STEP_PREPARE,
    ONESAY_AGENT_CALL_STEP_CONNECT_AUDIO,
    ONESAY_AGENT_CALL_STEP_CONNECTED,
    ONESAY_AGENT_CALL_STEP_RENDER,
    ONESAY_AGENT_CALL_STEP_BARGE_IN,
    ONESAY_AGENT_CALL_STEP_RELEASE,
    ONESAY_AGENT_CALL_STEP_COUNT
} onesay_agent_call_step_t;

typedef enum {
    ONESAY_AGENT_CALL_NOT_RUN = 0,
    ONESAY_AGENT_CALL_PASS,
    ONESAY_AGENT_CALL_FAIL,
    /* Barge-in only: marked, but the renderer never went quiet for 300 ms (for example silence frames). Never a pass. */
    ONESAY_AGENT_CALL_NOT_OBSERVED,
} onesay_agent_call_state_t;

typedef enum {
    ONESAY_AGENT_CALL_END_NONE = 0,
    ONESAY_AGENT_CALL_END_SETUP_FAILURE,
    ONESAY_AGENT_CALL_END_BUTTON,
    /* No longer set: there is no call time limit option. The value stays so the result line's names and numbers
     * do not change. */
    ONESAY_AGENT_CALL_END_MAX_DURATION,
    ONESAY_AGENT_CALL_END_AGENT_IDLE,
    ONESAY_AGENT_CALL_END_MEDIA_FAILURE,
    ONESAY_AGENT_CALL_END_DISCONNECTED,
    /* No longer set. The example waits through LiveKit's reconnect, and an end LiveKit declares is
     * ENDED with its reason. The value stays so the result line's names and numbers do not change. */
    ONESAY_AGENT_CALL_END_CONNECTION_EXPIRED,
    /* LiveKit reported the connection FAILED, so its engine will not retry; failure_reason is LiveKit's name for why (for example
     * "Participant Removed", "Room Closed" or "Max Retries"). A new call needs a new preparation; the example does not rejoin. */
    ONESAY_AGENT_CALL_END_ENDED,
} onesay_agent_call_end_t;

typedef enum {
    ONESAY_AGENT_CALL_HEAP_START = 0,
    ONESAY_AGENT_CALL_HEAP_CONNECTED,
    ONESAY_AGENT_CALL_HEAP_END,
    ONESAY_AGENT_CALL_HEAP_POINTS
} onesay_agent_call_heap_point_t;

typedef struct {
    uint32_t free_internal;
    uint32_t free_spiram;
    uint32_t minimum_free_internal;
    uint32_t largest_internal_block;
} onesay_agent_call_heap_t;

/* Board-agnostic system services supplied by app_main . monotonic_us also runs on official media threads:
 * thread-safe and bounded. Client clocks are never authority. */
typedef struct {
    void *context;
    onesay_reconnect_wait_fn wait;
    uint64_t (*monotonic_us)(void *context);
    uint64_t (*now_unix_ms)(void *context);
    void (*heap)(void *context, onesay_agent_call_heap_t *output); /* optional */
    uint32_t (*stack_high_water_bytes)(void *context); /* optional */
    /* Optional: one NUL-terminated line without newline for the console: the device-initiated call's start and report lines.
     * From SDK 0.1.10 a call from onesay_esp32_rtc_prepare prints no publication line (its microphone is LiveKit's own). */
    void (*print_line)(void *context, const char *line);
    /* Optional, a random 32-bit value (app_main: esp_random, the source LiveKit's
     * backoff_ms_for_attempt uses) for the jitter of the start waits; without it the jitter comes from monotonic_us. */
    uint32_t (*random_u32)(void *context);
} onesay_agent_call_port_t;

/* CreateRTCConnection answered 202, and the same key only replays that answer. Make next_idempotency_key return a new key for
 * createRTCConnection from now on, and write the Delegation bound to that key and this exact input, within wait_ms; length 0 selects none (an undelegated call).
 * Any other result ends the call (release runs). */
typedef onesay_err_t (*onesay_agent_call_renew_connection_fn)(void *context, const onesay_action_rtc_connection_create_input_t *input, uint32_t wait_ms,
    char *delegation_id, size_t capacity, size_t *length);

typedef struct {
    /* A Control owner with a key callback returning the original key per logical operation (createRTCConnection,
     * startDeviceAgentCall), Consent-bound where a Delegation applies. */
    onesay_esp32_control_config_t rtc_control;
    /* A current short-lived Device/AppSession bearer from the established authorization flow; never the long-lived Device
     * secret or a Platform, Provider or LiveKit secret. Loaded once, erased after the last call that borrows it. */
    onesay_credential_load_fn load_rtc_bearer;
    void *rtc_bearer_context;
    /* Optional, device-initiated calls only (a Human-started call fails at configure with it).
     * Loads the Device's long-lived secret, used once right before the start to publish the Device's capability report
     * (onesay_esp32_control_publish_capabilities). A report is fresh for 300 s, and an Application that requires capabilities admits
     * the call only against a fresh one (409 application_incompatible otherwise), so a board that published at boot cannot rely on it
     * minutes later. The secret is erased and freed at once. NULL publishes nothing (an Application without requirements). */
    onesay_credential_load_fn load_device_secret;
    void *device_secret_context;
    /* Optional, firmware-owned storage kept across calls (the configuration is cleared per call): the monotonic time (us) of the last
     * successful publish, 0 for none. Within ONESAY_AGENT_CALL_REPORT_REUSE_MS of it the example does not publish again. NULL
     * publishes before every start. */
    uint64_t *report_published_us;
    onesay_action_rtc_connection_create_input_t rtc_connection;
    const char *rtc_connection_delegation_id; /* NULL omits */
    onesay_agent_call_renew_connection_fn renew_rtc_connection; /* optional; without it a 202 ends the call */
    void *renew_context;
    /* Non-empty makes this a device-initiated call under the owner's standing Delegation (the
     * Agent profile: "call", the Environment's realtime Agent; the service refuses another profile with resource_not_found). The Device starts it with one startDeviceAgentCall for rtc_control's own Device and
     * Environment and source_id, joins with the answer's material and publishes on the answer's publication; the service
     * dispatches the Agent and LiveKit subscribes its output, so rtc_connection and renew_rtc_connection stay
     * empty. next_idempotency_key must return a new key for every
     * startDeviceAgentCall: after a 202 the next attempt continues the same call. Empty (the default) is the Human-started call. */
    char device_agent_profile[65];
    char source_id[31];
    uint32_t authorization_wait_ms; /* 0 selects 35 s; above 35 s fails at configure */
    /* Your firmware microphone (echo_cancelled must be true) and speaker, used through thin counting forwarders. */
    onesay_rtc_capture_callbacks_t capture;
    onesay_rtc_render_callbacks_t render;
    /* Optional; polled on the application thread every 100 ms. True ends the call (the board's button). */
    bool (*end_requested)(void *context);
    void *end_context;
    uint32_t agent_idle_end_ms; /* after the Agent has spoken, this long without a render write ends the call; 0 (the default) is off */
    /* The pinned runtime renders every subscribed audio track: LiveKit subscribes every track the join token's canSubscribe
     * allows. Your firmware attests that the Room holds only this Device and the Agent (the owner Human starts the Agent from the
     * calling application and no other participant joins). An attestation for the run plan, not authority (the token's grants and
     * the one-call Room are the fence); false fails at configure. */
    bool room_device_and_agent_only;
    /* False (the default) requires a passing barge-in for an overall pass. */
    bool barge_in_optional;
    /* Optional. Called once with the prepared session, after the prepare (or the device-initiated start) and before connect_audio,
     * the only time the SDK takes RPC handlers (onesay_esp32_rtc_prepare_rpc_receive); a board declares its own methods here. A non-OK
     * result does not end the call: it goes on without RPC methods. NULL (the default) skips it. */
    onesay_err_t (*prepare_rpc)(void *context, onesay_esp32_rtc_t *session);
    void *prepare_rpc_context;
} onesay_agent_call_config_t;

/* Content-free result: states, SDK error numbers, counters and heap/stack measurements only. No ID, endpoint, credential,
 * ticket or PCM. Times are milliseconds from connect_audio. audible_render_ms counts only writes holding a non-zero sample (a
 * content-free zero test), the pass basis; render_ms counts every accepted write, silence included. */
typedef struct {
    onesay_agent_call_state_t state[ONESAY_AGENT_CALL_STEP_COUNT];
    onesay_err_t error[ONESAY_AGENT_CALL_STEP_COUNT];
    onesay_agent_call_end_t end;
    /* LiveKit's name for why the connection ended, for server_ended (onesay_esp32_rtc_read_failure); empty otherwise. */
    char failure_reason[32];
    /* The service's public error code of the first failing step (control's last_error.code), such as
     * delegation_required; empty when that step had none. A public code, never an ID. */
    char server_error[48];
    /* After every end the device did not cause itself (ENDED with any LiveKit reason, DISCONNECTED), a
     * device-initiated call reads its call once from OneSay (getDeviceAgentCall; LiveKit's leave carries no application reason). call_read is true when that read succeeded; call_state is
     * the call's state (NONE: no call on record) and end_reason why it ended (NONE: no reason recorded). Closed sets, no ID. */
    bool call_read;
    onesay_device_agent_call_state_t call_state;
    onesay_device_agent_call_end_reason_t end_reason;
    /* The capability-report publish is best effort; when it failed, its SDK error and the
     * service's public code (empty if none). The start still runs and the service's admission decides; server_error stays the
     * first failing step's code. */
    onesay_err_t report_error;
    char report_code[48];
    onesay_agent_call_heap_t heap[ONESAY_AGENT_CALL_HEAP_POINTS];
    bool heap_measured[ONESAY_AGENT_CALL_HEAP_POINTS];
    uint32_t connect_ms;
    uint32_t call_ms;
    uint32_t capture_reads;
    uint32_t capture_samples;
    uint32_t render_opens;
    uint32_t render_writes;
    uint32_t render_frames;
    uint32_t render_ms;
    uint32_t audible_render_ms;
    uint32_t longest_render_run_ms;
    /* Milliseconds from connect_audio to the first accepted render write holding a non-zero sample, the
     * Agent's first audible audio (the speaker's own output latency is not added); first_audible_measured is false (JSON null)
     * when no such write came. LiveKit's ESP32 SDK has no first-frame or track-subscribed callback, so the example measures it
     * at its own render forwarder. */
    uint32_t first_audible_ms;
    bool first_audible_measured;
    uint32_t barge_in_stop_ms;
    uint32_t stack_high_water_bytes;
    bool retained;
    bool pass;
} onesay_agent_call_summary_t;

/* Forwarder state. The capture/render callbacks run on official media threads; counters are atomic and buffers are never
 * retained or copied. */
typedef struct {
    const onesay_agent_call_port_t *port;
    const onesay_rtc_capture_callbacks_t *firmware;
    atomic_uint_fast32_t reads;
    atomic_uint_fast32_t samples;
} onesay_agent_call_capture_t;

typedef struct {
    const onesay_agent_call_port_t *port;
    const onesay_rtc_render_callbacks_t *firmware;
    atomic_uint_fast32_t sample_rate;
    atomic_uint_fast32_t channels;
    atomic_uint_fast32_t opens;
    atomic_uint_fast32_t writes;
    atomic_uint_fast32_t frames;
    atomic_uint_fast64_t rendered_us; /* media time written */
    atomic_uint_fast64_t audible_us; /* media time of writes holding a non-zero sample */
    atomic_uint_fast64_t last_write_us; /* port monotonic time of the latest write; 0 before any */
    /* Port monotonic time of the first accepted write holding a non-zero sample (the Agent's first audio
     * handed to the speaker); 0 before any. Set once, by the render thread. */
    atomic_uint_fast64_t first_audible_us;
    /* The current and the longest run of writes without a quiet gap (media time): written by the render thread, read by
     * copy_counters, so atomic. */
    atomic_uint_fast64_t run_us;
    atomic_uint_fast64_t longest_run_us;
} onesay_agent_call_render_t;

/* Zero-initialized static storage, used by one application thread. A retained owner is never reused, moved or freed;
 * config and port dependencies then stay alive until onesay_agent_call_retry_release returns ONESAY_OK. */
typedef struct {
    onesay_agent_call_config_t *config;
    onesay_agent_call_port_t port;
    onesay_esp32_control_context_t control;
    uint8_t bearer[ONESAY_CONTROL_ACCESS_TOKEN_BYTES];
    size_t bearer_length;
    char delegation_id[31];
    onesay_esp32_rtc_t *session;
    onesay_agent_call_capture_t capture;
    onesay_agent_call_render_t render;
    uint64_t connect_us;
    atomic_uint_fast64_t barge_in_us; /* port monotonic time of the first mark during rendering; 0 if none */
    onesay_agent_call_summary_t summary;
} onesay_agent_call_t;

typedef onesay_err_t (*onesay_agent_call_configure_fn)(onesay_agent_call_config_t *config);

/* Runs one call on the calling application thread, which must not be an SDK/native/media callback. Returns ONESAY_OK only for
 * a passing call; the summary records every step either way. config is zeroed, filled by configure and then used as
 * caller-owned storage through release. */
onesay_err_t onesay_agent_call_run(onesay_agent_call_t *call, onesay_agent_call_configure_fn configure,
    onesay_agent_call_config_t *config, const onesay_agent_call_port_t *port);
/* Explicit bounded cleanup for a retained RTC owner after run. */
onesay_err_t onesay_agent_call_retry_release(onesay_agent_call_t *call);
/* Thread-safe (one atomic store) for your firmware's button or local voice detection: the user started talking over the Agent.
 * Only the first mark made while the Agent renders counts. Valid only while onesay_agent_call_run is running; never call it
 * concurrently with the start of a run, which clears the storage. */
void onesay_agent_call_mark_barge_in(onesay_agent_call_t *call);
/* Writes one NUL-terminated "ONESAY_AGENT_CALL {json}" line without newline. */
onesay_err_t onesay_agent_call_format_summary(const onesay_agent_call_summary_t *summary, char *output, size_t capacity,
    size_t *length);
/* firmware hook: the bearer callback, IDs, the media callbacks, network and trust. The default returns ONESAY_ERR_AUTH before any
 * Control or network activity. */
onesay_err_t onesay_agent_call_configure(onesay_agent_call_config_t *config);
/* Firmware hook, called by the demonstration app_main after each call's summary. Return true when the
 * next call should start (for example after a button press); the default returns false, so app_main ends after one call. */
bool onesay_agent_call_wait_next_call(void);
/* Demonstration app_main storage: Your supervisory code may retry a retained release after app_main returns. */
onesay_err_t onesay_agent_call_retry_app_release(void);
/* Demonstration app_main storage: onesay_agent_call_mark_barge_in on app_main's call, for firmware code that has no pointer to it,
 * such as a capture task's voice detection. Valid only from code that runs during the call, as the capture callbacks do. */
void onesay_agent_call_mark_app_barge_in(void);

#endif
