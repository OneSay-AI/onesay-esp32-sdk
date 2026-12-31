# OneSay ESP32 SDK component reference

Preview component. It provides the OneSay Task client (canonical bootstrap
binding, binary audio framing, contiguous ACK, transport replay, strict event ordering
and explicit overflow), a TLS WebSocket transport, the Control API client, and,
with `CONFIG_ONESAY_RTC_ENABLED`, RTC audio, packets, stream receive, an RPC
callee and Agent Control. Public APIs use OneSay types only; the LiveKit runtime
used for RTC stays private to the component.

The component contains no I2S, GPIO, DMA, microphone acquisition, concrete NVS
storage, board firmware or flashing workflow: those are provided by your
firmware. Board audio quality, echo cancellation and tuning are yours as well.

Start with the [quickstart](QUICKSTART.md). Four examples ship with the component,
listed in the README.

## Security model

Assume the firmware binary, symbols, decompiled code, protocols and connection
material are observable and reproducible. Local validation, capability flags and
private objects grant no authorization: OneSay's servers apply the same checks to
every client, including clients that bypass this SDK. Do not embed platform or
provider secrets or rely on firmware obscurity. Never embed or log real
credentials.

## Requirements

- ESP-IDF v6.0.2 exactly. The build verifies the framework sources it adapts and
  rejects other ESP-IDF revisions; link-time optimization (LTO) is not
  supported.
- The dependencies declared in `idf_component.yml`, resolved by the ESP-IDF
  Component Manager. The RTC target is ESP32-S3.
- TLS builds must enable `CONFIG_MBEDTLS_HAVE_TIME` and
  `CONFIG_MBEDTLS_HAVE_TIME_DATE` and must leave `CONFIG_ESP_TLS_INSECURE` and
  `CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY` disabled. The component refuses to
  compile with unsafe settings. Certificate verification, including validity
  dates, cannot be disabled.
- Your firmware sets a valid system clock before connecting; the SDK does not
  initialize or set device time. Expired, not-yet-valid, wrong-host and
  untrusted certificates are rejected before the WebSocket upgrade.
- For RTC, set `CONFIG_ONESAY_RTC_ENABLED=y` and load the component's
  `sdkconfig.rtc.defaults` before your project defaults. Your overrides must keep
  those security settings. RTC sources are left out of a Task-only build.

## Region selection

For `ONESAY_ENVIRONMENT_PRODUCTION`, choose the compiled region in Kconfig under `OneSay -> OneSay Production region` (`choice ONESAY_PRODUCTION_REGION`):

- `CONFIG_ONESAY_REGION_PRIMARY` (default): `ONESAY_REGION_PRODUCTION_PRIMARY_CONTROL_API` / `ONESAY_REGION_PRODUCTION_PRIMARY_REALTIME` (`https://api.onesay.com/v1` and `wss://realtime.onesay.com/v1`).
- `CONFIG_ONESAY_REGION_CELL2`: `ONESAY_REGION_PRODUCTION_CELL2_CONTROL_API` / `ONESAY_REGION_PRODUCTION_CELL2_REALTIME` (`https://api.onesay.cloud/v1` and `wss://realtime.onesay.cloud/v1`).

Active endpoint macros come from `onesay_esp32_regions.h` via `onesay_esp32_endpoints.h`; unselected region strings are not compiled into firmware binaries, and defining multiple region symbols simultaneously fails compilation. RTC media sessions connect to the `server_url` returned by admission.

## Capability report

Before the Task or RTC opens audio, the application publishes the Device capability report with
`onesay_esp32_control_publish_capabilities(context, device_secret, length, true)`: the server admits a Signal, and a Delegation for
`signal.open`, only while a present `audio.input` report of this Device is at most 300 s old. Publish it right before each connect or
reconnect. The call exchanges the Device secret for a short token and sends the report over TLS on the calling task, so that task needs room
for it: the examples (`examples/voice_button`, which publishes it in its connect and reconnect, and `examples/rtc_smoke`) set a
20480-byte main task stack.

## Task client

Supply already-captured PCM through `onesay_client_write_audio`; secure credential
access is provided by your firmware. Serialize client calls on the application
thread; `onesay_client_dispatch` delivers at most the requested number of events
on that thread. The SDK creates no capture thread.

`onesay_client_write_audio` borrows 16 kHz mono PCM s16le for the duration of the
call, copies an admitted frame into bounded replay storage, then sends it. You can
release or reuse the PCM after the call returns. A transport error may occur
after the copy; use the replay/resume decision for that retained frame rather
than writing the same audio again as a new frame. The transport callback also
borrows its frame only until it returns. Media time is the SignalStream sample
cursor, not wall time.

`onesay_client_accept_event` copies delivered events into the fixed output queue.
A result handler borrows its event and text only during the callback: copy any
result you need later into your own bounded storage, because dispatch erases the
queue slot as soon as the handler returns. Do not call back into the client or
reinitialize it from a result callback.

The bootstrap callback supplies only the Source and Room IDs plus a ticket.
Participant, publication, SignalStream, stream handle, Task and Artifact fields
must be empty: the client assigns them from the first valid lifecycle event and
rejects later identity changes. The client supports one dictation binding.

### Lifetime and close

Keep the client, the replay and event arrays, callback contexts and transport
dependencies alive until every live transport resource is released and deinit
completes. The normal connected path uses `onesay_client_disconnect`. An already
DISCONNECTED client rejects that call: `connection.closing` can set this state
without releasing the transport handle, so close any remaining resources through
the configured transport. A client that never created transport resources needs
no disconnect. If close fails, keep the contexts and storage and retry close.
`onesay_client_deinit` erases the client, replay and event storage; it neither
closes a live transport nor frees your memory.

Failed stop, close or destroy returns an error, keeps the transport handle and
keeps the closing fence active; send, poll and connect cannot reuse it. Retry
close once the transport can stop. Never free or reinitialize a retained
context. Closing clears the transport's receive queue, so reusing the context
cannot deliver unread messages from the previous connection.

### ACK, replay and overflow

ACKs release PCM only at an exact retained frame end, or at the last accepted
duplicate checkpoint. A full replay ring returns `client_buffer_overflow` and
fails the client; queued bytes stay intact until you tear the client down. To
avoid overflow, pause before the ring is full, deliver ACKs and resume writing
into released slots.

Retryable `rate_limited` during audio keeps the session and backlog and raises an
error callback without automatic replay: pause and choose a bounded retry; only
a contiguous ACK releases PCM. Non-retryable `rate_limited` and
`provider_rate_limited` are terminal.

`frame_invalid` and `frame_too_large` arrive in the protocol-error category with
the exact error code in the event. The callback fires once, the client fails,
and unacknowledged PCM stays available for inspection; replay, reconnect and
open are then rejected. Unknown error codes fail decoding.

Control timestamps are validated as calendar dates, times and offsets, including
UTC leap-second positions. Timestamp storage holds at most 39 bytes of content
(a limit of this C client, not of the wire format). Rejected Control input returns
a protocol error and marks the client FAILED; queued PCM stays intact and late
ACKs, replay and reconnect cannot release or send it. Disconnect and recover
explicitly.

## WebSocket transport

The transport uses `esp_websocket_client` 1.8.0 with certificate verification,
endpoints limited to the configured OneSay authorities, bounded queues and a
bounded reconnect policy. Socket I/O is non-blocking and each I/O deadline is
shared across retries. Ticket endpoint redirects are rejected. JSON is tokenized
with jsmn and validated by the SDK.

The opening handshake requires HTTP 101, a WebSocket Upgrade, the exact requested
subprotocol, a complete challenge response and a Connection upgrade token.
Unrequested extensions and redirects are rejected. Header names and permitted
whitespace are normalized; subprotocol values are case-sensitive. HTTP 401 and
403 report the ticket or Grant error, not a TLS flag.

`onesay_esp32_websocket_poll` sends the OneSay protocol `ping` every 15 s
(`ONESAY_ESP32_WEBSOCKET_HEARTBEAT_MS`), whatever else is sent, because only that
ping refreshes the participant lease. Call `poll` regularly while connected. Each
`pong` reaches the event handler as `ONESAY_EVENT_PONG`; after a runtime failure a
late `pong` is accepted and not delivered. A close with code 1008 and
`heartbeat_timeout` maps to network loss after queued events drain; other policy
closes are terminal. To reconnect, wait for an eligible error and a drained
queue: the transport replaces the failed connection with a fresh-ticket
connection and keeps the audio cursors. Fragmented messages are reassembled
within the bounded text buffer; WebSocket Ping/Pong frames are handled by the
transport.

## RTC admission

With `CONFIG_ONESAY_RTC_ENABLED`, `onesay_esp32_rtc.h` provides RTC admission
through the Control client. `onesay_esp32_rtc_prepare` uses your short-lived
bearer and your idempotency-key callback, validates the Room, AppSession and
connection generation, and keeps connection material in private storage.
`onesay_esp32_rtc_read_binding` copies only OneSay IDs, the original deadline
and the observed state. Preparation is not a connected or authorized media
session, and local disposal is not server revocation: revoke with the
`revokeRTCConnection` operation.

The caller first creates the Room, AppSession and Source through their Control
operations and supplies an appropriate short bearer; the SDK does not exchange
Device secrets or turn a Device into a Human principal. `onesay_esp32_rtc_prepare`
accepts a per-operation `delegation_id` argument (`NULL` omits it). The audio
configuration `delegation_id` field is kept for compatibility, checked for form
only and ignored from 0.1.10 (audio connect makes no Control request; leave it
empty). No operation inherits another's selector. After the join the SDK asks
Control nothing: packet, stream and RPC configuration are local, and LiveKit's
own subscription delivers the other participants' audio as the join token's
`canSubscribe` allows. For a delegated call, the Control
`next_idempotency_key` callback must return the original key bound to that
operation's Consent; a new random key cannot reuse it. The Device credential
exchanges (`exchangeDeviceAccessToken`, `exchangeDeviceProvisioningCode`) never
call the callback: the SDK gives each logical exchange its own fresh key and
reuses it only for that exchange's one transport retry. A provisioning code is
single-use: if a provisioning exchange still fails with
`ONESAY_ERR_WIFI_UNAVAILABLE` after its retry, the code may already be consumed,
and the Device then needs a new code. Every Control call logs one info line (tag
`onesay_control`) with the operation, HTTP status, response request ID and SDK
result; no key, token, body or credential is logged. With the RTC smoke
example's content-free `CONFIG_LOG_DEFAULT_LEVEL_WARN`, that line is compiled
out: set `CONFIG_LOG_MAXIMUM_LEVEL_INFO=y` and call
`esp_log_level_set("onesay_control", ESP_LOG_INFO)` to raise only this tag. The selector is request
metadata only: OneSay validates the signed identity, the exact Action, Grants and
the consumed Consent.

`onesay_esp32_rtc_prepare` refuses any `media_encryption` value (`e2ee`, `none`
or malformed) with `ONESAY_ERR_INVALID_ARG` before allocating or calling Control.
Leave the field absent; the server then selects `none`. End-to-end media
encryption and DataTracks are not supported on ESP32.

## RTC audio

`onesay_esp32_rtc_connect_audio` connects and publishes the microphone. From
0.1.10 it makes no service request of its own: the microphone is the Source the
owner named when the connection was created, and LiveKit publishes it at connect
under the join token's permissions, with its own default name, as LiveKit's SDKs
do. The service must have this enabled for your environment (OneSay switches it
on with the 0.1.10 release). Your firmware supplies only OneSay PCM callbacks and
a current Unix millisecond clock; it never creates a native Room or handles a
native token. An actual capture source is required; a null or dummy capturer is
not supported.

New Human audio keeps first-use publication material at most 60 seconds away and
within current quota; its original `authority_expires_at` may be later. The SDK
checks only that the material is present and well formed; the service judges
its expiry with the service's clock, as LiveKit's server judges a token, so a
board clock that is behind or ahead of the service does not refuse the connect.
The clock callback must still answer a non-zero time. Once attached, server
authority and quota still control media; a client clock or a successful connect
cannot extend them. Earlier publications keep their joint deadline.

Capture callbacks provide exactly the requested s16le samples at 16 kHz mono,
within the 640-sample bound. Format conversion, Opus encoding and media timing are
handled for you. Render callbacks receive decoded s16le audio at 8, 12, 16, 24 or
48 kHz, mono or stereo, up to 120 ms (5,760 frames); this version delivers 16 kHz
stereo. A successful write means your sink accepted the buffer, never that a person
heard it. Decoding and rendering run as in LiveKit's own example: `av_render`
decodes on its `Adec` task, resamples to 16 kHz stereo and calls your render
callback from its `ARender` task, with FIFOs of 32 KiB and 100 KiB in PSRAM. LiveKit's
subscriber task only queues packets, so it no longer decodes on the core that
encodes your microphone. The SDK adds no thread or queue of its own. RTC needs
PSRAM: the media runtime places these 132 KiB of FIFOs there when PSRAM is
enabled, and takes them from internal RAM otherwise. They are allocated during
the call, not when the render is created: the decoder's 32 KiB when the Agent's
audio stream starts, and the renderer's 100 KiB with its first frame. Without
enough memory the render fails for that stream, or the runtime renders on the
receiving task instead, as before this version.

All callbacks borrow buffers until they return, have a 40 ms completion budget,
and must not call SDK lifecycle APIs. When another Task or RTC owner holds the
microphone or speaker, `start`/`open` must return `ONESAY_ERR_RESOURCE_BUSY`
(`resource_busy`); the SDK never retries, steals or cancels the other owner. Media
starts later on the runtime's own threads, so read the first capture or render
failure, unchanged, with `onesay_esp32_rtc_read_media_status`; `ONESAY_OK` there
only means no failure was observed. A Task application reports the same code
from its own capture. The idempotent `cancel` callback may run concurrently and
must wake pending I/O without freeing its context. Keep callback contexts alive
until `onesay_esp32_rtc_close` succeeds. Serialize public calls on an instance;
the clock callback follows the same rule.

Connect makes one connection attempt; it does not retry an ambiguous server
outcome or create a new connection generation. A successful return means the
connection attempt was accepted. Read the state with
`onesay_esp32_rtc_read_binding`. A call started with
`onesay_esp32_device_agent_call_start` has a publication of its own, and
`onesay_esp32_rtc_read_audio_binding` reads its IDs; for a call from
`onesay_esp32_rtc_prepare` it answers `ONESAY_ERR_INVALID_ARG`, because there is
no separate publication. Neither proves remote playback or effective revocation.

### Join refusals and retries

A refused join cannot be told apart on the device: a OneSay denial (a denied or
revoked identity, or no eligible route), capacity or backpressure, and a
temporarily unavailable admission check all fail the same way. The connection is
retried with backoff up to `CONFIG_LK_MAX_RETRIES` (default 7, so up to 8
attempts); it then fails and `onesay_esp32_rtc_read_binding` reports
`ONESAY_RTC_FAILED`.

Do not treat `ONESAY_RTC_FAILED` as transient:

1. Read the connection with the `getRTCConnection` Control operation, using the
   binding's `connection_id`.
2. Revoke it with `revokeRTCConnection`, or let it expire.
3. Only then close the failed instance with `onesay_esp32_rtc_close` and call
   `onesay_esp32_rtc_prepare` again with a new key (a Device needs that key's own
   Consent).

A new preparation answers with typed Control errors. It also creates a new
durable admission, which can again meet capacity or backpressure.

### Close

Local close first cancels your I/O, then closes the Room, and only then releases
the capture and render owners. An unsuccessful cleanup keeps the SDK instance for
an explicit retry. Local disposal does not replace the `endRTCPublication` or
`revokeRTCConnection` operations; use them for authoritative stop and
revocation, and do not infer either from a client callback.

## RTC packets

Packets work the LiveKit way: the join token's `canPublishData` is the grant, and
livekit-server enforces it. After the audio connect, call
`onesay_esp32_rtc_configure_packet_policy` with your local
`onesay_rtc_packet_config_t`: up to eight unique `app.*` topics this device sends
on. It makes no request, has no expiry and needs no renewal; call it again to
replace the configuration, or with no topics to stop sending.

`onesay_esp32_rtc_send_packet` sends on a configured topic, reliable or lossy, to
LiveKit participant identities (`destination_identities`, up to 32), or to every
participant of the Room when there are none, as LiveKit does. It is one native
`livekit_room_publish_data` call on a connected session; while LiveKit reconnects
it is refused, and after the reconnect it works again with the same
configuration. Serialize calls with the lifecycle operations, do not call in from
callbacks, and keep borrowed buffers unchanged until the call returns.

The SDK reserves 128 bytes plus each destination identity's length plus 4 of the
wire ceiling (15360 bytes reliable, 1024 lossy) before payload bytes. For one
32-character destination and a lossy packet, at most 860 payload bytes are
accepted. The server still enforces wire size, quota and rate. Success means the
packet was handed to the transport, not that it was delivered, stored, committed
or received exactly once.

There is no packet receive API, no outbound RPC call, no targeted stream send and
no Agent execution on the device.

## Agent Control

Include `onesay_esp32_agents.h` and use:

- `onesay_esp32_agent_execution_create` with the generated create input;
- `onesay_esp32_agent_execution_get` with the generated Room/execution read input;
- `onesay_esp32_agent_execution_stop` with the generated Room/execution stop input.

Each call takes the Control context, an independent short-lived bearer, a typed
input and a separate `onesay_rtc_agent_execution_resource_t` output. No active RTC
connection is required. The caller is a Human AppSession; Device and delegated
Agent execution are not supported. Joining a Room or connecting audio never starts
an Agent.

Create selects one to eight unique publication IDs and a duration from 1 to 1200
seconds. `rtc.transcription.v1` results are optional. The server decides Grant,
Consent, selected input, model, region, privacy, budget, quota and execution;
local validation adds no trust. Get and stop name the exact Room and execution.
Stop stays available through current stop authority after a disconnect or after
the original create authority is gone; an accepted stop request does not mean the
Agent has stopped.

Create and stop use the idempotency-key callback; get sends no key or body. Each
operation makes one request and never retries, approves Consent or redispatches
automatically. Keep the original key and reconcile an ambiguous result by reading
the execution; a timeout cannot undo a server commit, and a missing create
response must not lead to a blind duplicate create.

Inputs are copied before callbacks. Keep the bearer bytes unchanged until the call
returns, use separate input, output and context storage, and serialize public
calls. Re-entry on the same Control context is rejected; failures clear the
output. The Control last-error accessor keeps the server error code, request ID
and retryability. No Provider credential or native Room, job or session is
exposed.

The output contains the complete AgentExecution resource. Keep the
`pending`, `running`, `unknown`, `stopped` and `failed` states, null values and
server timestamps as returned. `playback` is retired and always null.

## RTC stream receive

After RTC prepare and before audio connect, call
`onesay_esp32_rtc_prepare_stream_receive` once with one to four unique topics and
open, chunk and end callbacks. A topic is an `app.*` name or `lk.transcription`, on
which the Agent sends the words of the call; `lk.transcription` counts as two of the
four. This fixes the reader registrations for
the Room's lifetime; registering grants no receive rights. After the audio
connect, `onesay_esp32_rtc_configure_stream_receive` installs your local receive
configuration: the prepared topics to consume, the per-stream bounds (bytes,
duration, concurrent streams, stream IDs, frames and chunk size) and a clock. It
makes no request and has no expiry; a new configuration replaces it and ends
active streams with a failed end. Any participant of the one-call Room may send,
as LiveKit allows; the join tokens' grants are the fence.

Each prepared `app.*` topic has at most one active stream, `lk.transcription` two.
To receive the words, set `max_concurrent_streams` to at least 2, because the caller
and the Agent may speak at the same time.
A call may have any number of streams. The SDK keeps the newest `max_stream_ids`
(at most 64) stream IDs across configurations and does not take a stream with one
of them again. It checks chunk sequence, byte counts and the
stream's local duration (at most one hour), and exposes a callback handle, topic
metadata and, inside the open callback, the sender's LiveKit identity
(`participant_id` stays empty).

On `lk.transcription` the sender identity names whose words these are: this
device's own identity or the Agent's. The Agent's words are one growing stream per
reply, so append its chunks. The caller's words come as a new stream each time they
change, always with the whole text so far, so a new stream replaces the one before.
The words arrive only where the Agent's configuration publishes them.

Callback metadata and chunk bytes are borrowed until the callback returns. Text
chunks may split UTF-8 code points and are not NUL-terminated. Callbacks must be
bounded and thread-safe and must not call SDK APIs. Keep callback storage and
every clock context passed to stream configure alive until a successful RTC
close, including replaced or failed configurations. A failed close keeps the
storage for explicit cleanup.

Call `onesay_esp32_rtc_poll_stream_receive` from your serialized application loop
to end streams past their local duration when no event arrives. Poll
makes no network request and creates no timer or task. A busy poll returns an
error without disabling receive. An event that arrives during a poll or a configure
is lost: the streams active then get a failed end, and later ones are received. Only a normal end with the correct sequence and
declared length reports success. Local cancellation keeps the topic slot occupied
until the stream ends or the Room is destroyed. A successful end is not durable
completion.

## RTC RPC callee

RPC replies go only to the caller.

After RTC prepare and before audio connect, call
`onesay_esp32_rtc_prepare_rpc_receive` once with one to four unique `app.*`
methods, exactly one handler per method, `max_reply_bytes` (at most 15359) and a
shared context. Registration happens once before connect and stays for the Room's
lifetime; it grants no authority. After the audio connect,
`onesay_esp32_rtc_configure_rpc_receive` installs your local configuration: the
prepared methods to handle, the payload bound, the local duration of a request,
and a clock. Start the structure with `{0}`, so that a member you do not set is off. `max_request_ids` must be
1 to 64 and changes nothing. The call makes no request and has no expiry, and
the packet and stream configurations do not touch it. Outbound RPC calls are not supported.

`agent_callers_only` in that configuration says who may call:

- `false`, the default: any participant of the Room that may send data, as LiveKit allows.
- `true`: only an Agent that is in the Room now. Every other caller gets the fixed
  application error and your handler does not run. Set it when only the Agent should
  control the device. The SDK knows at most four Agents at once. It also refuses an Agent
  that LiveKit hides from the Room, a request sent with LiveKit's server API, and a first
  request that arrives before the Room has told the device about its Agent.

Handlers run synchronously on the receive thread; they must be bounded and
thread-safe and must not block or call SDK APIs. Each accepted request gets exactly
one reply. `ONESAY_OK` sends the handler's reply bytes (valid UTF-8, no NUL, within
the current configuration and `max_reply_bytes`). Any other return, a
configuration change, a missed deadline or a bound violation sends one fixed
application error without data. A call may have any number of requests. The SDK keeps
the newest 64 request IDs: a kept ID is never executed again and gets no
second reply. An older ID is forgotten, and a request that comes again with it is
executed again. If an action must not happen twice, check for that in your handler. The local deadline is the configured duration; the server still enforces the caller's timeout. A reply is an application response, never Action authority: privileged
effects need their own current Grant, Consent, input and receipt. Keep handlers
and context alive until a successful RTC close. At most two RTC instances per
process can hold RPC handlers at once.
