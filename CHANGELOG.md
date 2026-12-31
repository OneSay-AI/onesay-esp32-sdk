# Changelog

[English](CHANGELOG.md) | [简体中文](CHANGELOG.zh-CN.md)

## 0.2.0 (preview)

### Breaking changes

- **`agent_callers_only` in `onesay_rtc_rpc_policy_config_t` changes the structure size.** With `true`, only an Agent that is in the Room can call your RPC methods; every other caller gets the fixed application error and your handler does not run. The default is `false`: any participant that may send data can call, as before. The SDK knows at most four Agents at once. It also refuses an Agent that LiveKit hides from the Room, a request sent with LiveKit's server API, and a first request that arrives before the Room has told the device about its Agent. The member is the last one of the structure, whose size changes: compile your firmware again, and start the structure with `{0}` so that a member you do not set is off.
- **`max_request_ids` no longer limits how many RPC requests run.** Until 0.1.13, `onesay_esp32_rtc_configure_rpc_receive` accepted at most `max_request_ids` requests per configuration and 64 per Room, and refused every later one. Now a Room has any number of requests. The SDK always remembers the newest 64 request IDs and never executes a remembered one again; `max_request_ids` must still be 1 to 64 and has no other effect. If your firmware set it to 1 so that an action could run only once, move that check into your handler. A request that comes again after 64 newer ones is executed again, so an action that must not happen twice needs its own check too.

### Added

- **Custom device-tool component (`onesay_device_tools`) and reference examples (preview tree).** Added the reusable `onesay_device_tools` component (argument bounds checks and reserved tool-name validation) together with two reference examples in the SDK preview tree: `examples/device_tools_175c` (Waveshare ESP32-S3-Touch-AMOLED-1.75C) and `examples/device_tools_serial_printer` (example-layer ESC/POS serial thermal printer driver; the core SDK contains no printer code). These preview files remain omitted from the public release archive until server-side custom device tools open.
- **Realtime `lk.transcription` stream receive for the full call.** The SDK receives `lk.transcription` data streams across the entire call duration, and stream/RPC expiry tracking uses a monotonic clock so system-clock setbacks no longer stop incoming stream or RPC delivery.
- **`capacity_busy` error code for `startDeviceAgentCall`.** Added `capacity_busy` when no Room slot is available; board examples report this code accurately on refusal.
- **Optional BOX-3 AI voice status label (`CONFIG_ONESAY_AI_VOICE_LABEL`).** `examples/box3_agent_call` adds the `CONFIG_ONESAY_AI_VOICE_LABEL` Kconfig option (`"on"` or `"off"`), conditionally fetching `espressif/esp_lcd_ili9341` (`==2.1.0`) for the ILI9342C panel when set to `"on"`, with matching updates in `THIRD_PARTY_NOTICES.md`.
- **Tested component version lock and build-time drift check.** `idf_component.yml` fixes the 24 previously open transitive RTC dependencies so all 33 tested RTC components are pinned; `third_party/idf_compat/tested_components.cmake` and `components.cmake` compare `dependencies.lock` at build time and stop on version drift.

### Changed

- **`AgentExecution` `playback` field is retired and always `null`.** The wire field remains present for backward compatibility with earlier firmware and is always `null`.
- **RTC target scope explicitly stated.** Documentation explicitly scopes RTC to ESP32-S3 with PSRAM (the built and tested target; ESP32-P4 is not yet built or tested).

### Fixed

- **Transport, custom environment, and BOX-3 audio fixes.** The WebSocket transport refuses unknown URLs; builds selecting `ONESAY_ENVIRONMENT_CUSTOM` fail closed when URLs are unset; an unused log-tag warning in `src/rtc/rpc_owner.c` on release builds is removed; and `examples/box3_agent_call` fixes microphone mute button reads (`BSP_MUTE_STATUS`) and two-channel digital silence checks in `mic_check`.

## 0.1.13 (preview)

### Added

- **Published `sandbox_not_configured` error code.** Added `sandbox_not_configured` (HTTP 503, non-retryable, `resource`) to the generated Control contract error table, while keeping `ONESAY_SPEC_SHA256` at Contract Protocol 5 (`b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7`).

### Changed

- **On the Task voice connection, `quota_exceeded` is `ONESAY_ERR_INVALID_ARG`.** It was `ONESAY_ERR_RATE_LIMITED`, a class an application waits on and repeats, but the code is not retryable. It now arrives as `ONESAY_ERR_INVALID_ARG` with `retryable` false and its exact code in `content`, as a Control call reports it. Code that recognised a quota refusal by `ONESAY_ERR_RATE_LIMITED` on a Task event should read `content` instead.

### Fixed

- **Task voice connections accept the contract protocol 5 welcome.** The service sends `connection.welcome` with `contract_protocol` (the negotiated contract protocol), and the event decoder refused that welcome, so a dictation connection failed with `protocol_sequence_conflict` before it joined the room. The decoder now accepts `contract_protocol` when it is the SDK's contract protocol 5 and still refuses any other value or member.
- **A `task.failed` with `content_blocked` is decoded.** The code maps to `ONESAY_ERR_PROVIDER`, as its earlier value `provider_invalid_response` did, and the event keeps the exact code; the decoder no longer refuses the event.
- **Task `error` events with any service code are decoded, so money exhaustion is reported as itself.** The decoder knew only a hand-written list of codes and refused an `error` event with any other code, for example `budget_exceeded` when the account cannot pay for a dictation task, or a Consent refusal; the device then failed with `protocol_sequence_conflict` instead of the real cause. The decoder now takes each code's class from the SDK's generated error table (`onesay_control_contract.h`). Money exhaustion (`budget_exceeded`) arrives as `ONESAY_ERR_INVALID_ARG` with `retryable` false and its exact code, as a Control call reports it, never as a class to wait on and repeat; tell it by `content`. Retryable quota and rate codes are `ONESAY_ERR_RATE_LIMITED`, Consent and Delegation refusals `ONESAY_ERR_GRANT`, a retryable 503 such as `capability_authority_unavailable` `ONESAY_ERR_SERVICE_UNAVAILABLE`, an invalid request such as `task_profile_input_unsupported` `ONESAY_ERR_INVALID_ARG`. Codes that already had a class keep it, except `quota_exceeded` (see Changed). The event keeps the exact code in `content`. A code this SDK version does not list, which a later service version may add, arrives as `ONESAY_ERR_INVALID_ARG` with its exact code, never as a protocol error; only a code that is not lower snake case is refused.
- **`task.failed` and `signal.failed` events carry the code's `retryable`.** These events have no `retryable` member, so `retryable` was always `false`; the SDK now sets it from the error table, for example `false` for `content_blocked` and `no_speech` and `true` for `provider_unavailable`.

## 0.1.12 (preview)

### Breaking changes

- **Zero-initialized configuration uses Production (`ONESAY_ENVIRONMENT_PRODUCTION = 0`).** `ONESAY_ENVIRONMENT_PRODUCTION` moves to `0` and `ONESAY_ENVIRONMENT_CUSTOM` moves to `1`, so an `onesay_client_config_t` initialized with `{0}` or `memset` targets OneSay Production using the SDK's built-in addresses. Firmware that relied on a zero value for a custom node must select `ONESAY_ENVIRONMENT_CUSTOM` explicitly.

### Added

- **Build-time Production region selection via Kconfig (`ONESAY_PRODUCTION_REGION`).** Added generated `include/onesay_esp32_regions.h` and `include/onesay_esp32_endpoints.h` with Kconfig choice `CONFIG_ONESAY_REGION_PRIMARY` (default: `https://api.onesay.com/v1` and `wss://realtime.onesay.com/v1`) and `CONFIG_ONESAY_REGION_CELL2` (`https://api.onesay.cloud/v1` and `wss://realtime.onesay.cloud/v1`). Unselected region strings are excluded from compiled firmware `.rodata`.
- **Generated contract table additions (Contract Protocol 5 preserved).** Added published Agent Profile grants and error codes (`agent.profile.read`, `agent.profile.update`, `agent_profile_version_stale`, `agent_profile_invalid`, `agent_profile_binding_requires_republish`) and RFC 8628 hardware pairing error codes (`device_already_claimed`, `pairing_code_invalid`, `pairing_session_expired`) to `onesay_control_contract.h`, while keeping `ONESAY_SPEC_SHA256` at Contract Protocol 5 (`b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7`).

### Changed

- **Production projects build out of the box with no custom URLs.** The release Kconfig introduces `CONFIG_ONESAY_CUSTOM_ENVIRONMENT`, which defaults to `y` only once `CONFIG_ONESAY_CUSTOM_CONTROL_API_URL` or `CONFIG_ONESAY_CUSTOM_REALTIME_URL` is changed from its `custom.invalid` default (and `n` otherwise). `CONFIG_ONESAY_CUSTOM_ENDPOINTS_CHECK` now depends on `CONFIG_ONESAY_CUSTOM_ENVIRONMENT`, so Production-only builds succeed without disabling the check while custom-node builds still validate both URLs at build time.
- **Board example `nvs.example.csv` and release READMEs default to Production.** The exported `box3_agent_call` `nvs.example.csv` template omits `environment,data,string,0` so flashed boards connect to Production by default; set the NVS `environment` key to `0` and configure both custom URLs in `sdkconfig.defaults` before `idf.py set-target` to target another regional node.
- **Device-initiated calls name the Agent profile `call`.** The examples' documents (`agent_call`, `box3_agent_call` and the Quickstart) set `device_agent_profile` and the NVS key `agent_prof` to `call`: the Environment's realtime AI Agent and the one Agent profile OneSay offers. The service refuses any other profile with 404 `resource_not_found` (`details.resource` is `agent_profile`) before it creates anything, and `control->last_error.code` keeps the code.

### Fixed

- **Consent digest and transition parser alignment.** `onesay_consent_parse_digest_input` enforces `server_bound` only on Actions that declare it, and Consent snapshot transition validation skips local-clock expiry checks when no server timestamp is supplied.

## 0.1.11 (preview)

### Breaking changes

- **Contract protocol 5 (`ONESAY_ACTION_INPUT_SPEC_SHA256` updated).** The generated headers now carry contract protocol 5's registry digest (`b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7`), matching the paired service release that retires earlier contract protocols. Rebuild and flash firmware with `v0.1.11` before connecting to an upgraded environment; existing NVS settings on the board stay compatible.
- **Retired in-call Control operations, Actions and Grants removed from the generated contract.** `createRTCPublication`, `updateRTCSubscriptions` and `updateRTCPacketPolicy` are removed from the generated Control operation table, the retired Actions (`rtc.publication.create`, `rtc.subscription.update`, `rtc.packet.policy.update` and `rtc.agent_output.subscribe`) are removed, and the retired in-room Grants (`room.join`, `signal.audio.*`, `signal.data.*`, `rtc.subscription.configure`, `rtc.packet.*`, `rtc.stream.*` and `rtc.rpc.*`) are removed from the generated Grant list. `endRTCPublication` and all `livekit.*` Grants remain unchanged.

### Changed

- **Examples and generated C bindings aligned with contract protocol 5.** Generated headers and `rtc_smoke` follow contract protocol 5 cleanly, with no change to device-initiated call setup (`onesay_esp32_device_agent_call_start`, `onesay_esp32_device_agent_call_connect_audio`, `onesay_esp32_device_agent_call_read`) or LiveKit ESP32 reconnect behavior.

## 0.1.10 (preview)

### Changed

- **The SDK no longer judges the join material by the board's clock.** Like LiveKit's own SDKs, it sends the connection and publication material to the service, and the service judges its expiry with the service's clock: LiveKit's server allows a minute of difference. Up to 0.1.9 a board whose clock was more than about 5 seconds behind the service (for example, SNTP still syncing after boot) failed at `connect_audio` with `ONESAY_ERR_INVALID_ARG`; it now connects. The material is still checked for its presence and form, a clock callback that answers 0 is still refused, and each call still connects once. `now_unix_ms` stays in `onesay_rtc_audio_config_t` and in `onesay_esp32_device_agent_call_start`, and is no longer used to authorize anything.
- **`connect_audio` publishes the microphone the LiveKit way.** A call from `onesay_esp32_rtc_prepare` no longer asks the service for a separate publication: the microphone is the Source the owner named when the connection was created, and LiveKit publishes it at connect under the join token's permissions with its own default name, as LiveKit's SDKs do. `connect_audio` makes no service request of its own, and `onesay_esp32_rtc_read_audio_binding` answers `ONESAY_ERR_INVALID_ARG` for such a call because there is no separate publication to read. `source_id` and `delegation_id` stay in `onesay_rtc_audio_config_t` and are checked for their form only. A call started with `onesay_esp32_device_agent_call_start` works as before. **This needs the service side:** OneSay enables it for an environment with this release, and a board on 0.1.10 should be used only on an environment where it is enabled. **The agent_call examples print no `ONESAY_AGENT_CALL_PUBLICATION pub_...` line any more:** there is no separate publication to name, so start the Agent call from the device (set `device_agent_profile`, the BOX-3 board's `agent_prof`); starting an Agent on a 0.1.10 board's microphone from your own app returns in a later release.
- **A reconnect presents the join token, as LiveKit's ESP32 SDK ships it: the refreshed-token reconnect of 0.1.7 is gone.** From 0.1.7 to 0.1.9 the SDK kept the token LiveKit's server refreshes during a session and presented it on reconnect (an interim patch). 0.1.10 removes that patch: LiveKit's reconnect presents the join token, as client-sdk-esp32 0.3.11 does, so a reconnect after that token expired, or after the call ended, is refused; start a new call then. While the token is valid, LiveKit's own reconnect continues the call as before.
- **The device hears the Agent through LiveKit's own subscription, and the subscription request is gone.** `onesay_esp32_rtc_update_subscriptions` and `onesay_rtc_subscription_config_t` are removed. LiveKit subscribes the Agent's track under the join token's permission, so during the call the device asks the service nothing. Code that called the function no longer compiles: remove the call.
- **The `agent_call` examples follow.** The configuration fields `read_agent_output`, `read_agent_output_context`, `agent_output_publication_id`, `agent_output_wait_ms`, `subscription_delegation_id`, `rotate_subscription_key` and `rotate_context`, the field `subscription` of `onesay_agent_call_rtc_binding_t`, the step `SUBSCRIBE` and the line `ONESAY_AGENT_CALL_AWAIT_AGENT_OUTPUT` are removed, and no Delegation is chosen after the join. Remove these fields from your board layer.
- **Packets, streams and RPC use local configuration instead of a policy request.** `onesay_esp32_rtc_configure_packet_policy` takes an `onesay_rtc_packet_config_t` (the topics you send on) and makes no service request; `onesay_esp32_rtc_read_packet_policy` is removed. A packet names LiveKit participant identities (`destination_identities`), and none sends to everyone in the Room. In `onesay_rtc_send_packet_t` the fields `participant_ids` and `participant_count` are now `destination_identities` and `destination_count`. `onesay_esp32_rtc_configure_stream_receive` and `onesay_esp32_rtc_configure_rpc_receive` take only the session and an `onesay_rtc_stream_policy_config_t` or `onesay_rtc_rpc_policy_config_t`: their Control context, bearer, policy input, Delegation and clock arguments are gone (the clock is a field of the configuration). `participant_id` is always empty in the stream and RPC callbacks: the sender is a LiveKit identity. The join token's data permission is what LiveKit enforces.
- **A join no longer fails when LiveKit's first answer arrives in parts.** The WebSocket client can hand LiveKit's signaling message to the component in several pieces, and client-sdk-esp32 0.3.11 decodes each piece by itself, so on some networks a call now and then ended before it started, with `Failed to decode signal res` in the log. The build carries the file `core/signaling.c` of [client-sdk-esp32 pull request 144](https://github.com/livekit/client-sdk-esp32/pull/144) (currently open and not yet merged upstream), unchanged, until a LiveKit release has it. The pieces are put together up to 262,144 bytes; a longer message is dropped. Nothing changes in your code or configuration.
- **The generated contract follows the service.** New: nine `livekit.*` grants and the error codes `client_permission_denied`, `client_device_not_found` and `content_blocked` (none is retryable). No existing name changes. The interface version is the same as 0.1.8 and 0.1.9, so the service does not refuse boards on those versions with `capability_registry_mismatch`.
- **The device-initiated call needs 0.1.9 or later.** The 0.1.8 release declares the two functions but cannot make the call: both return `ONESAY_ERR_INVALID_ARG` before any request.

## 0.1.9 (preview)

### Added

- **The SDK passes on a 202's `retry_after_ms`, and the device-initiated start backs off the way LiveKit does.** After a call that returned `ONESAY_ERR_RESOURCE_BUSY` for a 202 (a Room still being prepared), `onesay_esp32_control_last_retry_after_ms(context)` gives the server's hint (250-5,000 ms; 0 when there was none). No existing function changes. In `agent_call` and `box3_agent_call`, a board-started call waits the hint first, else 100 ms, then doubles each wait up to 5 s with up to 100 ms of jitter from the board's random source (`esp_random`), for at most 9 starts (before: 1 s doubling to 5 s, 6 starts). A cold start now usually answers on its second attempt, about a quarter of a second after the first. A call that a person starts keeps its 6 attempts, since each of them asks the owner for a new Consent; its first wait is the hint when that is longer than 1 s, so it never gives up sooner than before. The control context gains a field, so rebuild against the 0.1.9 headers.
- **The end reason `not_joined`.** `onesay_esp32_device_agent_call_read` decodes `not_joined`, a call the board never joined (its first answer expired before it joined, or the Room closed with nobody in it): start a new call. OneSay sends it only to boards built for a later version of its interface; 0.1.9, like 0.1.8, reads `ended` for such a call, so a 0.1.8 board's call read keeps working.
- **The generated contract follows the service.** New rows in the Control operation table (`getDeviceAgentCall`, `startDeviceAgentCall`), two read inputs (`onesay_action_rtc_connection_presence_read_input.h`, `onesay_action_agent_sandbox_session_read_input.h`), the `agent_sandbox.*` and `billing.*` grants and three `billing_*` error codes. No existing name changes.
- **`first_audible_ms` in the call summary of `agent_call` and `box3_agent_call`.** The `call` object of the `ONESAY_AGENT_CALL {json}` line gains `first_audible_ms`: the milliseconds from `connect_audio` to the first speaker write that holds the Agent's audio, so the time until the Agent is first heard, without the speaker's own output delay; `null` when the Agent was never heard. The examples measure it in their own speaker forwarder; the SDK's interface does not change.

### Fixed

- **0.1.9: a Control API call retries a dropped connection before it sends anything.** When the connection or its TLS handshake fails before any byte of the request is sent (`esp_http_client_open` returns `ESP_ERR_HTTP_CONNECT`, for example `mbedtls_ssl_handshake returned -0x7280`, a connection closed during the handshake), the SDK tries again at most twice, after about 0.5 s and then 1 s plus up to 0.25 s of jitter, with the same `Idempotency-Key`. Each retry logs one warning line that names the error; when the last attempt fails, the call still returns `ONESAY_ERR_WIFI_UNAVAILABLE` and logs the final error. Before, one such failure ended the call, so a reference example ended its setup as `setup_failure`. A call whose request was already sent is never retried, so a request is never sent twice, and a rejected server certificate is not retried. No function or field changes.
- **`agent_call` and `box3_agent_call` keep the call through LiveKit's reconnect.** While LiveKit reconnects (`RECONNECTING`, a retry LiveKit bounds itself), the call waits and goes on once connected again, as LiveKit's own examples do. Only LiveKit's own failure or disconnect ends the call, recorded as `ended` with LiveKit's reason in `failure_reason`, or as `disconnected` when LiveKit gave none. The end reason `connection_expired` is no longer used.
  While LiveKit reconnects, the button still ends the call, and the Agent-idle time counts again from the
  reconnect's end. OneSay's SDK takes the token the server refreshes during the call (`refresh_token`, since 0.1.7), so a reconnect
  within the same running call is not refused because of time; the join token is valid for up to 6 hours or until the call's
  authorization ends. A reconnect after the call has ended is refused: start a new call.

### Removed

- **`agent_call` and `box3_agent_call` no longer have a call time limit option.** The
  configuration field `max_call_ms` (off by default) is removed, with the boards' `BOARD_MAX_CALL_MS`: a call ends when the person
  hangs up, the Agent or the service ends it (for example when the money runs out), LiveKit ends the connection, or the media fails.
  The end value `max_duration` is no longer produced; its number stays, so result lines keep their numbers. Code that set
  `max_call_ms` no longer compiles: remove that line. `agent_idle_end_ms` is unchanged (off by default).

### Service change (no SDK change)

- **An Environment without the trial is refused with 403 `capability_not_enabled`, which is not retryable.** When the Device's Environment does not have the trial switched on for an Action (no Consent setup), OneSay's service now answers `capability_not_enabled` with `details.required_setup` (`consent_cleanup_scope`, `consent_cleanup_service` or `consent_policy`) and `details.action_id`, instead of the retryable 503 `capability_authority_unavailable`. The 0.1.8 and 0.1.9 components decode `capability_not_enabled` as not retryable, so a board stops instead of retrying: contact OneSay to switch the trial on for the Environment. A 503 `capability_authority_unavailable` now always means that the service is briefly busy.

### Upgrade

- The OneSay component is 0.1.9. Firmware built with 0.1.8 keeps working against the service; rebuild with 0.1.9 for the `retry_after_ms` back-off and `not_joined`.

## 0.1.8 (preview)

### Added

- **A Device can start an Agent call itself.** `onesay_esp32_device_agent_call_start` makes one request (`startDeviceAgentCall`) under the standing Delegation that the Device's owner created; the service creates the call, answers the join material and the microphone publication, and dispatches the Agent once the microphone is published. Join with `onesay_esp32_device_agent_call_connect_audio`, which joins and publishes on LiveKit's own ESP32 path, and close with `onesay_esp32_rtc_close`; leaving the Room ends the call. While the Room is still being prepared the answer is `ONESAY_ERR_RESOURCE_BUSY`: wait your own bounded time and call again with a new idempotency key. The standing Delegation is created and revoked only by the Device's owner, never with Device credentials; from then on each call is charged to the owner's account by usage, until they revoke it. Device-initiated calls are off by default: OneSay switches them on per Environment, and until then the start is refused with `capability_not_enabled` (403). A `source_id` that is not the Device's own active microphone is refused with `resource_not_found` (404). For now a device-initiated call lasts at most 6 hours.
- **After OneSay removes the Device from its call, the Device can read why.** `onesay_esp32_device_agent_call_read` (`getDeviceAgentCall`) answers the Device's newest call: its state and, once it has ended, its `end_reason`: `budget_exceeded`, `quota_exceeded`, `delegation_revoked`, `delegation_required`, `grant_missing`, `horizon` or `ended`.
- **`agent_call` and `box3_agent_call` can start the call from the board.** Set `device_agent_profile` (in `box3_agent_call`, the NVS key `agent_prof`) and the example makes the start, joins and publishes; the Agent's voice is subscribed automatically. Without it, the examples work as before: you start the Agent and give the board its output. When the firmware provides `load_device_secret` (BOX-3: `dev_secret` from NVS), the example publishes the Device's capability report before the start (best effort, reused for 240 seconds with `report_published_us`). After LiveKit's `Participant Removed`, the example reads the call and its result line carries `call_state` and `end_reason`.
- **`box3_agent_call`: BOOT hangs up, and the next press starts the next call**, with no reset, on a call the board starts itself. Its start line names every missing setting, and its result line carries the service's error code (`server_error`). A missing Wi-Fi setting is now error 3 and any other missing setting error 1; error 6 is kept for credentials.

### Changed

- **Update to this version.** It follows the current contract revision of OneSay's service, and the board reports that revision with its capabilities. The service released with this version refuses an AppSession for firmware built with 0.1.7 (`capability_registry_mismatch`); rebuild and flash your firmware with 0.1.8.
- **`onesay_delegation_workspace_kind_t` is renumbered.** The standing Delegation adds values to this enum, so most later values move by one or more. Rebuild against the 0.1.8 headers, and never store or send these values: they are internal workspace values.
- **A new error code, `capability_not_enabled`.** It is added at the end of the error list, so every existing error value keeps its number.
- **A release build that selects the custom environment stops when its URLs are unset** (`CONFIG_ONESAY_CUSTOM_ENDPOINTS_CHECK`, on by default): the Control API URL must start with `https://` and the Realtime URL with `wss://`. Firmware that never selects the custom environment can turn the check off.
- **A start is refused with 429 `budget_exceeded` when the owner's account cannot pay for the Agent:** its allowance is used up, or the owner is a personal account, which device-initiated calls do not support yet. Nothing is created. If the money runs short when the Agent is about to join, OneSay removes the Device before the Agent speaks, and the read answers `end_reason` `budget_exceeded`; a call that reaches the money limit later reads `ended`.

### Known issues

- **Correction: the Device-started Agent call does not work in 0.1.8; use 0.1.9 or later.** In 0.1.8 `onesay_esp32_device_agent_call_start` and `onesay_esp32_device_agent_call_read` return `ONESAY_ERR_INVALID_ARG` before any request, because the released operation table has no row for either; 0.1.9 has both rows. In 0.1.8, do not set `device_agent_profile` (or the NVS key `agent_prof`): the example then tries to start the call itself, and every run fails at `prepare` with error 1.
- The Device-started Agent call is not yet verified on a device. It needs the OneSay service that serves `startDeviceAgentCall`.

## 0.1.7 (preview)

### Added

- **`onesay_esp32_rtc_read_failure`: why a connection failed, in LiveKit's words.** LiveKit reports a connection `FAILED` only when it will not retry: the server removed the participant or closed the Room, or LiveKit's retries are spent. The SDK then records LiveKit's own name for the reason (for example `"Room Closed"` or `"Max Retries"`), and `onesay_esp32_rtc_read_failure` returns it with `final` set; while connecting, connected or reconnecting the reason is empty. The `agent_call` and `box3_agent_call` examples end such a call with the new end reason `ended` and print `failure_reason`. A new call needs a new preparation; the SDK does not rejoin.

### Changed

- **RTC connection material is accepted up to the service contract's lifetime limit.** The SDK accepted connection material that lived at most 65 seconds; it now accepts material up to the contract's limit (`ONESAY_RTC_CONNECTION_MAX_MATERIAL_TTL_SECONDS`, 21600 seconds) plus 5 seconds of clock skew, as the JavaScript SDK does. The SDK then accepts LiveKit's default six-hour join token, and never past the connection's own `expires_at`. Publication binding, packet and subscription material keep their 60-second contract. 0.1.7 follows the updated service's contract revision: the service before that update refuses its requests with 409 `capability_registry_mismatch`, so update when OneSay updates the service.

### Fixed

- **A reconnect after the join token expired is no longer refused.** LiveKit's ESP32 SDK 0.3.11 ignores the token the server refreshes during a session (`SignalResponse.refresh_token`), so a reconnect presented the expired join token and the call ended. The SDK now keeps the refreshed token while connecting and while connected, and a reconnect presents it, as LiveKit's JavaScript SDK does (`third_party/livekit_audio_name/refresh-token.patch`, applied after `audio-track-name.patch`). The patch is interim: it goes once the service issues devices LiveKit's usual join-token lifetime and revokes a device through LiveKit's participant removal and the check that runs at every join.
- **`box3_agent_call` downloads only the esp-sr version it builds with.** `components/box3_board` left `esp-sr` open (`*`), so the component manager's first solve downloaded the newest esp-sr (2.6.1, about 187 MB) before the RTC settings brought in `esp_capture` 0.7.11, which pins esp-sr 2.1.5, the version the example builds with. `box3_board` now declares `esp-sr` `==2.1.5` with the RTC settings, as `esp_capture` does, so a clean build downloads only 2.1.5. The firmware still builds with 2.1.5.

### Note

- Updating an existing clone with `git checkout` does not convert files that are already checked out; clone the `v0.1.7` tag again.

## 0.1.6 (preview)

### Fixed

- **`make_nvs.py` works with ESP-IDF 6.0.2.** `examples/box3_agent_call/make_nvs.py` stopped with `Only .bin extension allowed` on every system, as ESP-IDF 6.0.2's `nvs_partition_gen.py` writes only a file whose name ends in `.bin` and the script's temporary file ended in `.tmp`. The temporary file now ends in `.bin`. On any failure the script still leaves no image, an earlier one included.
- **A clone on Windows keeps the files the build checks.** Git for Windows converts line endings on checkout by default (`core.autocrlf=true`), so the build stopped at `Patch hash mismatch`: `third_party/livekit_audio_name/audio-track-name.patch` no longer matched its checksum. The repository now has a `.gitattributes` that turns line-ending conversion off, so every file checks out exactly as released on Windows, macOS and Linux. If you cloned 0.1.5 with `-c core.autocrlf=false` or edited `make_nvs.py` yourself, a fresh clone of 0.1.6 needs neither.

## 0.1.5 (preview)

### Changed

- **An Agent whose expiry is later than the length you asked for is accepted.** `onesay_esp32_agent_execution_create` accepted an Agent only when its `expires_at` was no later than its start plus the requested length; it now accepts a later `expires_at` up to the service's 1,200-second limit, as the service may give an Agent more time than asked. A reply past that limit is still refused.

## 0.1.4 (preview)

### Changed

- **`box3_agent_call` follows LiveKit's ESP32 examples for audio.** Echo cancellation comes from the AEC source that ships with `esp_capture`, and the Agent's voice plays through `av_render`'s FIFO with a fixed output format, as in LiveKit's examples. The example runs code from the board's external RAM (`CONFIG_SPIRAM_FETCH_INSTRUCTIONS`).
- **`box3_agent_call` uses a 3 MB app partition** (LiveKit's minimal table: `nvs`, `phy_init` and one 3 MB app, no OTA). Flash the whole image with `idf.py flash`; the settings partition `nvs` keeps its place and size.
- **TLS stays as LiveKit ships it.** The example configurations no longer set `CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY`: server certificates are always verified with ESP-IDF's certificate bundle. If you copy settings into your own project, copy only the two `CONFIG_MBEDTLS_HAVE_TIME` lines the README names.
- **The documents say where each command runs.** Every `python` and `idf.py` command runs in a terminal where ESP-IDF's environment is active, and the README links Espressif's Get Started guide for ESP-IDF 6.0.2. The Device secret is turned into hex with one Python line instead of `xxd`.
- **Your service URLs come with your account.** The README says that OneSay sends them with your account details.

- **A proxy's error is read as the proxy meant it.** When an answer does not come from OneSay's service itself, for example from a proxy or load balancer in front of it, the SDK maps it by its HTTP status as LiveKit's own API clients do: 502, 503 and 504 return `ONESAY_ERR_SERVICE_UNAVAILABLE` and 429 returns `ONESAY_ERR_RATE_LIMITED` (both retryable with the same idempotency key), 401 returns `ONESAY_ERR_AUTH` and 403 `ONESAY_ERR_GRANT`. A temporary 503 from the service itself (`service_unavailable` and the other retryable 503 codes) also returns `ONESAY_ERR_SERVICE_UNAVAILABLE`. Before, these returned an invalid-argument error. The examples' retry now covers them.

### Added

- `examples/box3_agent_call/make_nvs.py`: writes the board's settings image from your `nvs.csv` with ESP-IDF's generator. It refuses a file that still holds a placeholder value or a `dev_secret` that is not hex, and on any failure it leaves no `nvs.bin`, so the flash command that follows fails instead of writing an empty or old image.

## 0.1.3 (preview)

### Changed

- **It follows the current contract revision of OneSay's service.** A device's AppSession is no longer limited to 1,200 seconds, and its expiry can move later while it runs. Firmware built with 0.1.2 refuses such an AppSession, so rebuild with this version.
- **`agent_call` and `box3_agent_call` set no time limit of their own.** A call ends when the Agent ends it, the service closes it, the connection is lost, the button is pressed or the media fails. `max_call_ms` and `agent_idle_end_ms` are off at 0, the default; set them if your product wants a limit.
- **A lost connection ends the call.** The examples do not wait for the SDK's own reconnect. A drop later than about a minute into the call is reported as `connection_expired`: the connection's first credential is no longer accepted, so start a new call.
- **The examples use a 1.9 MiB app partition** (`partitions.csv`, no OTA). With Opus and echo cancellation the image does not fit the 1.5 MiB single-app table.

### Added

- `onesay_agent_call_mark_app_barge_in`: lets your own voice detection or button interrupt the Agent from a task that runs during the call.

## 0.1.2 (preview)

### Changed

- **It follows the current contract revision of OneSay's service.** Firmware that reports its capabilities (`onesay_esp32_control_publish_capabilities`) must be rebuilt with this version; until then the current service refuses the report with 409 `capability_registry_mismatch`, which retrying does not fix. Requirements, Delegations and AppSessions created before the service update are refused once and must be created again; that needs no firmware change. **The BOX-3 example does not report capabilities, so a board built from 0.1.1 keeps working without a new flash.**
- The SDK's APIs and behaviour are unchanged from 0.1.1, and so are its known issues.

## 0.1.1 (preview)

### Changed

- **Rebuild your firmware with this version.** It follows the current contract revision of OneSay's service. A device built with 0.1.0 can be refused by the current service when it reports its capabilities or opens an AppSession.
- **Known issues** are updated to our tests on the current service: see the README.

### Added

- **`service_unavailable`:** the service can answer that it is briefly unavailable. The SDK reports it as `ONESAY_ERR_SERVICE_UNAVAILABLE`, and its reconnect policy retries it within its attempt bound.

### Known issues

- **Renewal errors still occur.** A long call's authority is renewed while it runs. On the current service, renewal errors occurred in two of the seven calls above and none of them ended a call; on the previous service, late renewals ended four of seven long calls early. Handle a call that ends early, for example by offering to start a new one.
- **Reading an Agent's state during a call.** On the previous service, calls that read the Agent's state about every 0.65 seconds both ended early. On the current service, six calls that read it about every 10 seconds reached their planned end. During a call, read an Agent's state no more often than about every 10 seconds, or rely on the events.
- **Call length.** A call cannot outlast the device's current authorization, which lasts 900 seconds and is not yet renewed during a call. An Agent asked for longer than the time left is cut to it: in our tests, 840 seconds asked gave between 797 and 826.

## 0.1.0 (preview)

The first version. APIs may change during 0.x.

### Added

- **Voice tasks:** a task client over a TLS WebSocket, with ordered events, acknowledgements, replay on reconnect and explicit overflow.
- **RTC audio:** join a room, publish 16 kHz mono audio from your capture callback and receive decoded audio in your render callback (8, 12, 16, 24 or 48 kHz, mono or stereo), on ESP32-S3 with PSRAM. ESP32-P4 is declared, not yet built or run by us.
- **RTC packets, streams and RPC replies** in a room: the code is here, and OneSay's server does not offer them yet.
- **AI Agents:** a device can be the microphone and speaker of an Agent that a person starts and stops.
- **Control API:** token exchange, device provisioning and the device capability report.
- **Examples:** `voice_button`, `rtc_smoke`, `agent_call`, and `box3_agent_call`, a reference example for the ESP32-S3-BOX-3.

### Verified

On one ESP32-S3-BOX-3, against a pre-production environment: a voice task from recorded speech to the final result; a person hearing a clear, complete reply from an AI Agent; several turns using recorded speech; calls up to about 4 minutes; the board ending a live call itself, once.

### Known limits

- Not yet verified on a device: interrupting the Agent, longer calls, and a live conversation with several turns. ESP32-P4 is not yet built or run by us.
- The board starts hearing the Agent about 25 seconds after the Agent's output appears, so its first words can be lost.
- **Silent audio frames on ESP32-S3.** On the ESP32-S3-BOX-3, with the same firmware, a call can receive audio frames at about 50 a second from its first seconds, instead of about 5 between replies, most of them digital silence. In such calls in our tests, outgoing audio fell to about 24 frames a second and about half of the microphone frames were dropped, so the Agent may not hear the user reliably. It did not end any call in our tests. We do not yet know its cause and have no workaround.
- **Calls can end early when a renewal is late.** A long call's authority is renewed while it runs; when a renewal is late, the call ends before its planned end. On the previous version of our service this happened in four of seven long calls, after 166 to 460 seconds, including calls that read the Agent's state only about every 10 seconds. The one long call on the current version did not end early, but one call does not show the issue is gone. Handle a call that ends early, for example by offering to start a new one.
- **Frequent reads during a call may end it early.** Reading an Agent's state many times a second during a call made early ends more likely in our tests: reading about every 0.65 seconds, neither of two calls reached its planned end; about every 10 seconds, one of three; with no reads, three of four, the fourth ending 7 seconds after the Agent started for a reason we have not found. These are small samples. During a call, avoid reading an Agent's state; rely on the events.
- **Call length.** A call cannot outlast the device's current authorization, which lasts 900 seconds, and it is not yet renewed during a call. An Agent asked for longer than the time left is cut to it: in our test, 840 seconds asked gave 826.
- **The Agent API accepts up to 20 minutes.** `max_duration_seconds` is at most 1,200 s, and the examples default to that limit and refuse more; a later version follows the server when it lifts this. Today a call is shorter, as the device's authorization limits it to 900 seconds (see Call length). They do not stop on a short quiet, so a device learns the Agent has stopped when the server closes its connection, and we have not measured how soon that is.
- Calls are not yet reliable: an earlier series of five on our internal firmware had four run their full 4 minutes and one end early.
- `rtc_smoke` ends `FAIL` at `rtc_packet_policy` with error 1, as OneSay's server does not offer packets yet.
- A call that reaches the Agent's full length ends with a verification failure in the logs. It is the normal end of the call.
- ESP-IDF 6.0.2 only. Espressif chips only, by the terms of Espressif's components.
