#ifndef ONESAY_ESP32_RTC_H
#define ONESAY_ESP32_RTC_H

#include "onesay_esp32_control.h"
#include "onesay_action_rtc_connection_create_input.h"
#include "onesay_action_device_agent_call_start_input.h"
#include "onesay_rtc_connection_contract.h"

/* Available only with CONFIG_ONESAY_RTC_ENABLED. One instance owns one original
 * admission. It never exchanges Device secrets, refreshes tokens or reconnects
 * as a new generation. Native runtime objects and connection material are private.
 * Preparing admission alone never means connected, published or heard.
 * Audio connect joins the Room and publishes the microphone directly under the
 * join token's grants through the official native runtime, with no Control
 * request. */
typedef struct onesay_esp32_rtc onesay_esp32_rtc_t;

/* Narrow PCM callback contract for the private official capture/render bridge.
 * No new task transport, audio queue, codec, resampler, HAL or thread is provided.
 * Callbacks execute on the official media runtime's threads. All buffers are
 * borrowed only until return and must not be retained. firmware start/open must
 * explicitly reject hardware another Task/RTC owner holds with
 * ONESAY_ERR_RESOURCE_BUSY (read back by onesay_esp32_rtc_read_media_status);
 * the SDK never retries, steals or cancels the other owner.
 * Every callback must finish within the supplied 40 ms I/O budget (lifecycle
 * callbacks have the same limit). cancel may run concurrently, must wake pending
 * I/O without freeing context, and is idempotent. No SDK lifecycle API may be
 * invoked from these callbacks. Keep callbacks/context alive until joined close.
 * A successful render write means accepted by your firmware sink, never remote heard.
 * Source authorization remains exclusively server-owned. */
#define ONESAY_RTC_PCM_CALLBACK_TIMEOUT_MS 40U
#define ONESAY_RTC_RENDER_MAX_FRAMES 5760U /* bounded 120 ms at 48 kHz */
typedef struct {
    void *context;
    onesay_err_t (*start)(void *context);
    /* Exactly sample_count s16le samples, fixed 16 kHz mono, <= existing 640
     * Task PCM bound. No partial-success return, silence synthesis or retry. */
    onesay_err_t (*read)(void *context, int16_t *samples, uint32_t sample_count, uint32_t timeout_ms);
    void (*cancel)(void *context);
    void (*stop)(void *context);
    /* Your firmware's declaration that read delivers PCM with
     * acoustic echo cancelled against this device's own render output (for
     * example AEC on the codec's loopback reference). The SDK never performs,
     * measures or verifies AEC; false (zero-initialized) declares none. */
    bool echo_cancelled;
} onesay_rtc_capture_callbacks_t;

typedef struct {
    void *context;
    /* Exact upstream-decoded interleaved s16le format; unsupported formats fail.
     * The bridge does not convert formats or invent a source capture clock. */
    onesay_err_t (*open)(void *context, uint32_t sample_rate, uint8_t channels);
    onesay_err_t (*write)(void *context, const int16_t *samples, uint32_t frame_count,
        uint32_t pts_ms, uint32_t timeout_ms);
    /* Optional actual sink latency. Absent/failure remains unknown. */
    onesay_err_t (*latency_ms)(void *context, uint32_t *latency_ms);
    void (*cancel)(void *context);
    void (*close)(void *context);
} onesay_rtc_render_callbacks_t;

typedef enum {
    ONESAY_RTC_PREPARED = 0,
    ONESAY_RTC_CONNECTING,
    ONESAY_RTC_CONNECTED,
    ONESAY_RTC_RECONNECTING,
    ONESAY_RTC_FAILED,
    ONESAY_RTC_CLOSED
} onesay_rtc_state_t;

typedef struct {
    char connection_id[32];
    char room_id[32];
    char participant_id[32];
    char app_session_id[35];
    uint64_t connection_generation;
    char expires_at[36];
    onesay_rtc_state_t state;
} onesay_rtc_binding_t;

/* One synchronous canonical createRTCConnection through the existing Control
 * owner. Caller serializes calls and supplies a short-lived bearer, borrowed
 * only for this call. The caller's credential and input storage are not owned.
 * The stable idempotency key/error metadata remain owned by Control. No retries.
 * delegation_id is an optional per-operation selector, never permission. With
 * a selector, the Control key callback must return the original Consent-bound key.
 * NULL omits it; no selector is retained or inherited by later operations.
 * On success *output owns bounded private storage and must be closed. On failure
 * *output is NULL; server outcome may still be unknown, as for generic Control.
 * ONESAY_ERR_RESOURCE_BUSY means the Room is still being prepared (202): call
 * again later with a new key (for a Device, with that key's own Consent).
 * Do not pass an output slot that already owns another instance. */
onesay_err_t onesay_esp32_rtc_prepare(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length,
    const onesay_action_rtc_connection_create_input_t *input,
    const char *delegation_id,
    onesay_esp32_rtc_t **output);

/* Copies content-free original binding and native observation. Observed state
 * is not server authority or proof of remote playback; no native handle/token
 * is returned. Calls on this instance require external serialization. */
onesay_err_t onesay_esp32_rtc_read_binding(const onesay_esp32_rtc_t *session,
    onesay_rtc_binding_t *output);

/* Why the native connection failed, as LiveKit's engine recorded it (livekit_room_get_failure_reason) when it reported
 * LIVEKIT_CONNECTION_STATE_FAILED. reason is LiveKit's own name for it (livekit_failure_reason_str, for example "Participant
 * Removed"); empty while connecting, connected or reconnecting. final is true exactly when a reason was recorded: LiveKit reports FAILED
 * only when it will not retry (a retry is RECONNECTING). A new connection then needs a new preparation; the SDK does not reconnect.
 * Calls on this instance require external serialization. */
typedef struct {
    bool final;
    char reason[32];
} onesay_rtc_failure_t;

onesay_err_t onesay_esp32_rtc_read_failure(const onesay_esp32_rtc_t *session,
    onesay_rtc_failure_t *output);


/* The existing Human or delegated Device/AppSession path. This API does not exchange
 * Device credentials or reinterpret a Device as a Human principal. Source must
 * already exist and be authorized for the original connection. Clock callbacks
 * are bounded and may not reenter SDK APIs; client time is not server authority.
 * The callback/config values are copied. Keep their contexts alive until close.
 * Lifecycle methods require external serialization, including the clock calls. */
typedef struct {
    char source_id[31];
    /* Reserved for compatibility; checked for form only and ignored (audio
     * connect makes no Control request). Leave empty. */
    char delegation_id[31];
    onesay_rtc_capture_callbacks_t capture;
    onesay_rtc_render_callbacks_t render;
    uint64_t (*now_unix_ms)(void *context);
    void *clock_context;
    /* True for a conversation (the Agent's interruption
     * detection hears echo as the user talking). connect_audio then returns
     * ONESAY_ERR_AUDIO_CAPTURE before any request, clock read or media owner
     * unless capture.echo_cancelled is declared; the session stays unattempted. */
    bool require_echo_cancelled;
} onesay_rtc_audio_config_t;

typedef struct {
    char publication_id[31];
    char source_id[31];
    char signal_id[31];
    uint64_t publication_generation;
    char authority_expires_at[36];
} onesay_rtc_audio_binding_t;

/* Exactly one native connect attempt and, from 0.1.10, no Control request: the microphone is the one
 * covered by the connection when it was created (the Source the owner named in the connection's Delegation), and LiveKit publishes it
 * at connect under the join token's grants with its own default name and source MICROPHONE, as LiveKit's clients do; the service
 * records it from LiveKit's track_published webhook. bearer, config->source_id and config->delegation_id are checked for form only.
 * No replacement generation or second attempt follows a failure. Success means native connect accepted, not actual network
 * connection, publication, playback or hearing. A failed attempt still needs local close; revokeRTCConnection is the caller's.
 * No secret/native handle is exposed. firmware capture/render use the official media pipeline directly. */
onesay_err_t onesay_esp32_rtc_connect_audio(onesay_esp32_rtc_t *session,
    onesay_esp32_control_context_t *control, const uint8_t *bearer, size_t bearer_length,
    const onesay_rtc_audio_config_t *config);

/* The LiveKit way, the Device starts an Agent call for
 * itself under its owner's standing Delegation with ONE canonical startDeviceAgentCall (POST /devices/{device_id}/agent-calls).
 * The service writes the Room, the Device AppSession, this connection and the microphone publication on input->source_id and
 * answers the LiveKit join material and the publication; the Device then only joins and publishes (no createRTCConnection, no
 * separate publication request, no agent.execution.create: the Agent is dispatched by the service once the microphone is published).
 * input->device_id and environment_id must be the Control context's own (the bearer is that Device's access token); the
 * caller cannot name another Device. now_unix_ms only has to answer non-zero: the service judges the material's expiry with its own
 * clock, as LiveKit's server does, and the board's clock is never compared with it (from 0.1.10).
 * One request, no retries. ONESAY_ERR_RESOURCE_BUSY means 202 (the Room's native runtime is preparing); as for every 202, Control
 * does not deliver its body, so the caller waits its own bounded time (the examples: 1 s, doubling to 5 s) and calls again with a
 * NEW idempotency key; the service continues this Device's one unfinished call. A new key is also correct after a retryable
 * 5xx (D13). A refusal keeps the service's code in control->last_error.code: delegation_required (no current standing
 * Delegation), delegation_revoked, grant_missing, resource_not_found (404: input->source_id is not this Device's own active
 * microphone, or input->agent_profile is not an Agent profile the service offers: "call", the Environment's realtime Agent,
 * or "text_reply", its pipeline Agent, which answers in text only, on LiveKit's text stream topic "lk.transcription": prepare that
 * topic with onesay_esp32_rtc_prepare_stream_receive before the connect and configure it after), capability_not_enabled (403: device-initiated calls
 * are not switched on for the Device's Environment, the default; or, for "text_reply", the Environment has no pipeline Agent that can
 * run, or the service cannot answer in text), budget_exceeded (429: the owner's balance cannot cover the start; with the service update that adds the balance
 * check), and capability_authority_unavailable (503, retryable: call again later with a new key). Every other refusal (for example
 * 409 consent_request_mismatch) is final as well. On success *output is PREPARED and owns the admitted publication; join it
 * with onesay_esp32_device_agent_call_connect_audio and close it with onesay_esp32_rtc_close (leaving the Room ends the call).
 * The standing Delegation itself is created and revoked only by the Device's Human owner, never with Device credentials. */
onesay_err_t onesay_esp32_device_agent_call_start(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length,
    const onesay_action_device_agent_call_start_input_t *input, uint64_t now_unix_ms,
    onesay_esp32_rtc_t **output);

/* Joins the Room of a session from onesay_esp32_device_agent_call_start and publishes the microphone on its admitted
 * publication through LiveKit's own connect and track publish: exactly one native connect attempt and NO Control request.
 * config->source_id must be the started source and config->delegation_id empty. It refuses a session from
 * onesay_esp32_rtc_prepare, and onesay_esp32_rtc_connect_audio refuses a started session, so no second publication is minted.
 * Success, failure and cleanup are as onesay_esp32_rtc_connect_audio. */
onesay_err_t onesay_esp32_device_agent_call_connect_audio(onesay_esp32_rtc_t *session,
    const onesay_rtc_audio_config_t *config);

/* The state of the Device's newest call, and why it ended, as getDeviceAgentCall answers it.
 * Content-free: the call and Room ids are checked, never returned. Both sets are closed: the decoder refuses any other value, so a
 * new state or end_reason in the service contract needs an SDK release that adds it here. */
typedef enum {
    ONESAY_DEVICE_AGENT_CALL_NONE = 0, /* the Device has no call ({"data":[]}) */
    ONESAY_DEVICE_AGENT_CALL_STARTING,
    ONESAY_DEVICE_AGENT_CALL_READY,
    ONESAY_DEVICE_AGENT_CALL_EXECUTING,
    ONESAY_DEVICE_AGENT_CALL_ENDED,
} onesay_device_agent_call_state_t;

typedef enum {
    ONESAY_DEVICE_AGENT_CALL_END_REASON_NONE = 0, /* no reason: the call has not ended, or the Device has no call */
    ONESAY_DEVICE_AGENT_CALL_END_REASON_BUDGET_EXCEEDED,
    ONESAY_DEVICE_AGENT_CALL_END_REASON_QUOTA_EXCEEDED,
    ONESAY_DEVICE_AGENT_CALL_END_REASON_DELEGATION_REVOKED,
    ONESAY_DEVICE_AGENT_CALL_END_REASON_DELEGATION_REQUIRED,
    ONESAY_DEVICE_AGENT_CALL_END_REASON_GRANT_MISSING,
    ONESAY_DEVICE_AGENT_CALL_END_REASON_HORIZON,
    ONESAY_DEVICE_AGENT_CALL_END_REASON_ENDED,
    /* v0.1.9: the Device never joined the call (its first answer expired, or LiveKit closed a Room nobody joined); start again. */
    ONESAY_DEVICE_AGENT_CALL_END_REASON_NOT_JOINED,
} onesay_device_agent_call_end_reason_t;

typedef struct {
    onesay_device_agent_call_state_t state;
    onesay_device_agent_call_end_reason_t end_reason;
} onesay_device_agent_call_t;

/* Reads the Device's newest call once (getDeviceAgentCall: GET, the context's own Device in the path, no body, no idempotency
 * key, no Delegation, no retry). Use it after LiveKit reported FAILED with "Participant Removed" (onesay_esp32_rtc_read_failure):
 * LiveKit's leave carries no application reason, and OneSay records why it removed the Device. device_id must be the context's
 * own Device. The answer is decoded exactly: state is one of starting, ready, executing or ended; end_reason is present only when
 * ended and is one of budget_exceeded, quota_exceeded, delegation_revoked, delegation_required, grant_missing, horizon, ended or
 * not_joined (v0.1.9).
 * Anything else (another field, a second call, an unknown value) is ONESAY_ERR_INVALID_ARG. A Control refusal keeps its code in
 * control->last_error.code. On every failure *output is cleared (state NONE). */
onesay_err_t onesay_esp32_device_agent_call_read(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length, const char *device_id, onesay_device_agent_call_t *output);

/* Copies the admitted publication's validated binding of a session from onesay_esp32_device_agent_call_start, including after a
 * failed native attempt. It is not a statement of publish success. A session from onesay_esp32_rtc_prepare has no OneSay publication
 * from 0.1.10 (its microphone is LiveKit's own, covered by the connection): ONESAY_ERR_INVALID_ARG with *output cleared. */
onesay_err_t onesay_esp32_rtc_read_audio_binding(const onesay_esp32_rtc_t *session,
    onesay_rtc_audio_binding_t *output);

/* Media start runs later on the official runtime's threads, so connect_audio
 * success cannot report it. This copies the first firmware capture start and render
 * open failure, each unchanged; ONESAY_ERR_RESOURCE_BUSY means your firmware refused
 * hardware held by another Task/RTC owner. ONESAY_OK only means no failure was
 * observed, never that media flows or is heard. Available after connect_audio
 * created the media owners, until close; calls require external serialization. */
typedef struct {
    onesay_err_t capture;
    onesay_err_t render;
} onesay_rtc_media_status_t;

onesay_err_t onesay_esp32_rtc_read_media_status(const onesay_esp32_rtc_t *session,
    onesay_rtc_media_status_t *output);

/* Packets on this audio session, LiveKit's way. After the join the SDK asks Control nothing: the join token's
 * canPublishData is the grant (livekit-server enforces it), and the topics this device sends on are your own local
 * configuration. There is no policy request, Delegation, material or expiry, and nothing to renew. Any participant of the
 * one-call Room may receive. Packet receive is not exposed: the pinned official callback omits the reliability mode.
 *
 * Configure only installs the local configuration (0 topics turns sending off); it needs a session whose connect_audio
 * reached the native runtime with the data capability, and it can be called again to replace the configuration. Calls
 * require external serialization and cannot originate inside native/firmware callbacks. The server enforces the grant, quota and
 * the full wire size; the local checks are consistency only. */
#define ONESAY_RTC_PACKET_SEND_TOPICS 8U
#define ONESAY_RTC_PACKET_MAX_DESTINATIONS 32U
#define ONESAY_RTC_PACKET_IDENTITY_MAX_BYTES 128U /* one LiveKit participant identity */
#define ONESAY_RTC_PACKET_RELIABLE_MAX_WIRE_BYTES 15360U
#define ONESAY_RTC_PACKET_LOSSY_MAX_WIRE_BYTES 1024U
typedef struct {
    size_t topic_count;
    char topics[ONESAY_RTC_PACKET_SEND_TOPICS][65]; /* unique app.* topics */
} onesay_rtc_packet_config_t;

/* A local clock for the receive bounds below (stream and RPC durations); never authority. Only the time that passes counts, so it may
 * be the wall clock: when that is set back during a call, nothing ends and receive goes on. Set forward, it ends the streams active at
 * that moment; a clock that only counts up (esp_timer_get_time) never does. An answer of 0 means no clock and stops receive until the
 * next configure. */
typedef struct {
    uint64_t (*now_unix_ms)(void *context);
    void *context;
} onesay_rtc_packet_clock_t;

typedef struct {
    const uint8_t *payload;
    size_t payload_length;
    const char *topic; /* one of the configured topics */
    /* LiveKit participant identities (1..ONESAY_RTC_PACKET_IDENTITY_MAX_BYTES bytes, unique), as LiveKit's
     * destination_identities; none (count 0) sends to every participant of the Room, as LiveKit does. */
    const char *const *destination_identities;
    size_t destination_count;
    bool reliable;
} onesay_rtc_send_packet_t;

onesay_err_t onesay_esp32_rtc_configure_packet_policy(onesay_esp32_rtc_t *session,
    const onesay_rtc_packet_config_t *config);

/* One native livekit_room_publish_data on a CONNECTED session: a synchronous upstream handoff only, not receipt, delivery,
 * durable storage or business commit. No retries, queue or transport wrapper. The payload is bounded conservatively below
 * ONESAY_RTC_PACKET_RELIABLE_MAX_WIRE_BYTES (reliable) or ONESAY_RTC_PACKET_LOSSY_MAX_WIRE_BYTES (lossy) less the envelope. */
onesay_err_t onesay_esp32_rtc_send_packet(onesay_esp32_rtc_t *session,
    const onesay_rtc_send_packet_t *packet);

/* The pinned native reader provides four topic slots, one active stream each.
 * A topic is an app.* name, which takes one slot, or lk.transcription, on which
 * LiveKit Agents sends the words of a call: it takes two slots, so the caller's
 * words and the Agent's may overlap. Other lk.* topics are refused.
 * Registration occurs only before connect, avoiding unsafe native concurrent
 * register/unregister. Registration and configuration grant nothing: any
 * participant of the one-call Room may send, as LiveKit allows. Native chunks
 * and trailers omit the sender and its reader keys only by stream ID, so the
 * SDK keys every stream by its ID. The number of streams in a call is not limited.
 * No targeted stream send, inline-content delivery, MIME/name projection,
 * retry, queue, framing, scheduler or upstream patch is supplied here. */
#define ONESAY_RTC_STREAM_RECEIVE_TOPICS 4U
typedef struct {
    uint32_t local_handle; /* Callback correlation only, not a resource or native ID. */
    char participant_id[32]; /* Always empty: the sender is a LiveKit identity, not a OneSay ID. */
    char topic[65];
    bool is_text;
    bool has_total_bytes;
    uint64_t total_bytes;
    /* The sender's LiveKit identity, only inside on_open. On lk.transcription it is the
     * participant whose words these are: this device's own identity, or the Agent's. */
    const char *sender_identity;
} onesay_rtc_received_stream_t;

/* On lk.transcription the Agent sends its own words as one growing stream per reply:
 * append its chunks. The caller's words come as a new stream each time they change,
 * always with the whole text so far: a new stream replaces the one before it. */

/* All values/content are borrowed only until return. Text content is bytes,
 * may span UTF-8 codepoints across chunks, and is not NUL-terminated. Callbacks
 * run on the native receive thread or an explicit poll/close caller. They must
 * be bounded, externally thread-safe, and must not call any SDK APIs.
 * A non-OK open/chunk return cancels local consumption only. The complete
 * callback/context storage must live until successful RTC close. on_end OK
 * requires an actual normal trailer, correct sequence and declared byte count;
 * it is not durable/business completion or proof of remote hearing. */
typedef struct {
    size_t topic_count;
    char topics[ONESAY_RTC_STREAM_RECEIVE_TOPICS][65];
    void *context;
    onesay_err_t (*on_open)(void *, const onesay_rtc_received_stream_t *);
    onesay_err_t (*on_chunk)(void *, uint32_t local_handle, const uint8_t *, size_t);
    void (*on_end)(void *, uint32_t local_handle, onesay_err_t);
} onesay_rtc_stream_receive_config_t;

/* Call once after rtc_prepare and BEFORE connect_audio. Native topic contexts
 * are never dynamically freed/unregistered; successful Room destroy joins
 * their lifetime. Failed connect/close retains the original owner for cleanup. */
onesay_err_t onesay_esp32_rtc_prepare_stream_receive(onesay_esp32_rtc_t *,
    const onesay_rtc_stream_receive_config_t *);

/* Your local receive configuration: which prepared topics are consumed and the
 * per-stream bounds. It asks Control nothing, has no expiry and replaces any
 * earlier configuration (ending active streams with a failed end); topic_count 0
 * stops consumption. Call it after connect_audio created the native owners. The
 * clock callback/context must be thread-safe, bounded and retained until
 * successful RTC close, even after a replacement: native callbacks may still
 * borrow an older clock. External serialization of public SDK calls does not
 * serialize them with native callbacks. Maximum native stream ID length is 36;
 * the newest max_stream_ids (<= 64) IDs are kept, also across replacements, and a
 * stream with one of them is not taken again. */
typedef struct {
    size_t topic_count;
    char topics[ONESAY_RTC_STREAM_RECEIVE_TOPICS][65]; /* prepared topics, unique */
    uint64_t max_stream_bytes; /* 1..1048576 */
    uint32_t max_duration_ms; /* 1..3600000, a local bound */
    uint32_t max_concurrent_streams; /* 1..4, at most max_stream_ids; at least 2 for lk.transcription, or overlapping words are lost */
    uint32_t max_stream_ids; /* 1..64, the IDs kept */
    uint32_t max_frames_per_stream; /* 1..65536; an Agent's reply on lk.transcription is sent word by word */
    uint32_t max_wire_bytes; /* 1..65536, per chunk */
    onesay_rtc_packet_clock_t clock;
} onesay_rtc_stream_policy_config_t;

onesay_err_t onesay_esp32_rtc_configure_stream_receive(onesay_esp32_rtc_t *,
    const onesay_rtc_stream_policy_config_t *);

/* Call periodically from the serialized application loop. No SDK timer/task is
 * created. A stream past its local duration without another native event becomes
 * a failed end on the next poll, event or close, never a synthetic normal trailer.
 * Poll returns INVALID_ARG if policy is unavailable; PROTOCOL on concurrent use
 * without itself disabling reception. A concurrent native event which cannot
 * acquire the bounded callback owner is lost, not queued or retried: the streams
 * active at that moment get a failed end, and later streams are received. */
onesay_err_t onesay_esp32_rtc_poll_stream_receive(onesay_esp32_rtc_t *);

/* RPC callee only. The pinned official runtime owns request IDs, ACK, framing,
 * correlation and transport; its reply-destination correction
 * addresses every ACK and result to the original caller only. There is no
 * outbound call: the pinned runtime has no invoke API. Declare 1-4 unique app.*
 * methods, each with exactly one handler, after rtc_prepare and BEFORE
 * connect_audio; native registration is never undone while the Room lives.
 * Declaration grants no authority and a payload/result never authorizes an
 * Action: Actions still need their own current Grant/Consent, input and receipt.
 *
 * Handlers run synchronously on the native receive thread. They must be bounded,
 * non-blocking, thread-safe and must not call SDK APIs. The request and reply
 * storage are borrowed only until return. Exactly one reply per accepted request:
 * ONESAY_OK sends reply->length bytes (valid UTF-8, no NUL, within the current
 * configuration and max_reply_bytes); any other return, a configuration change,
 * deadline miss or bound violation sends one fixed application error without
 * data. A Room may have any number of requests. The newest 64 IDs are remembered,
 * whatever max_request_ids says and also across policy updates: a remembered ID
 * is never executed again and gets no second reply, including an ID first
 * refused while a policy update or close was in progress. An older ID is
 * forgotten, and a request that comes again with it is executed again: an action
 * that must not happen twice needs a check of its own in your handler. While two native threads record at once, a new ID is not recorded:
 * it is never executed and that delivery gets the fixed failure. No retry, queue,
 * worker, timer, transport, or exact incoming-timeout claim is provided: the
 * local deadline is the policy duration/hard ceiling, the server keeps its own.
 * Keep handlers/context alive until successful RTC close. */
#define ONESAY_RTC_RPC_RECEIVE_METHODS 4U
#define ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES 15359U /* official v1 bound: < 15360 */
typedef struct {
    char participant_id[32]; /* Always empty: the caller is a LiveKit identity, not a OneSay ID. */
    char method[65];
    const char *payload; /* Valid UTF-8, NUL-terminated; empty when absent. */
    size_t payload_length;
    uint64_t deadline_unix_ms; /* Local bound only, not server/peer authority; 0 in the server-authorized mode. */
} onesay_rtc_rpc_request_t;
typedef struct {
    char *payload; /* SDK-owned zeroed buffer; never retain or replace it. */
    size_t capacity; /* max_reply_bytes + 1 */
    size_t length;
} onesay_rtc_rpc_reply_t;
typedef onesay_err_t (*onesay_rtc_rpc_handler_t)(void *context,
    const onesay_rtc_rpc_request_t *request, onesay_rtc_rpc_reply_t *reply);
typedef struct {
    char method[65];
    onesay_rtc_rpc_handler_t handler;
} onesay_rtc_rpc_method_t;
typedef struct {
    size_t method_count;
    onesay_rtc_rpc_method_t methods[ONESAY_RTC_RPC_RECEIVE_METHODS];
    size_t max_reply_bytes; /* 1..ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES, one owned buffer */
    void *context;
} onesay_rtc_rpc_receive_config_t;

/* Call once after rtc_prepare and BEFORE connect_audio. At most two prepared
 * RTC instances per process may own RPC handlers until each one's successful
 * close; exhaustion returns ONESAY_ERR_NO_MEMORY. Failed connect/close retains
 * the owner and its native registrations for cleanup. */
onesay_err_t onesay_esp32_rtc_prepare_rpc_receive(onesay_esp32_rtc_t *,
    const onesay_rtc_rpc_receive_config_t *);


/* Your local configuration for the default mode: which prepared methods are
 * handled and their bounds. It asks Control nothing, has no expiry and replaces
 * any earlier configuration; method_count 0 refuses every request. By default
 * any caller of the one-call Room may call (the join tokens' grants are the
 * fence). With agent_callers_only true only an Agent that is in the Room now may
 * call; every other caller gets the fixed application error, and its ID is not
 * remembered. At most four Agents are known at once. Refused too: an Agent that
 * LiveKit hides from the Room, a request sent with the server API, and a first
 * request that arrives before the Room has told the device about its Agent. The
 * local deadline of a request is max_duration_ms from its arrival. The newest
 * 64 request IDs are kept, also across replacements; the number of requests has
 * no limit. max_request_ids is kept for compatibility: it has to be 1..64 and
 * changes nothing. Start the structure with {0}, so that a member you do not set
 * is off. Call it after connect_audio created the
 * native owners; it is refused for a server-authorized owner and while a
 * handler runs. The clock rules of configure_stream_receive apply. */
typedef struct {
    size_t method_count;
    char methods[ONESAY_RTC_RPC_RECEIVE_METHODS][65]; /* prepared methods, unique */
    uint32_t max_payload_bytes; /* 1..ONESAY_RTC_RPC_MAX_PAYLOAD_BYTES, requests and replies */
    uint32_t max_duration_ms; /* 1..60000, a local bound */
    uint32_t max_request_ids; /* 1..64; checked, without effect */
    onesay_rtc_packet_clock_t clock;
    bool agent_callers_only; /* false (the default): any participant of the Room; true: only an Agent */
} onesay_rtc_rpc_policy_config_t;

onesay_err_t onesay_esp32_rtc_configure_rpc_receive(onesay_esp32_rtc_t *,
    const onesay_rtc_rpc_policy_config_t *);

/* Local disposal: cancel pending firmware I/O, close/destroy the official room, then
 * close the official capture/render owners, erase and
 * free SDK storage. Must run outside native callbacks. The caller must keep any
 * borrowed media owner alive until success. A failed native destroy retains
 * *session for explicit cleanup; success clears the caller's pointer.
 * This is not server revocation/effective-stop proof. Use the existing canonical
 * revokeRTCConnection operation for business revocation; local close cannot
 * revive a revoked generation and does not mint replacement material. */
onesay_err_t onesay_esp32_rtc_close(onesay_esp32_rtc_t **session);

#endif
