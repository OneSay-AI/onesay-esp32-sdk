# AI Agent call example

[English](README.md) | [简体中文](README.zh-CN.md)

This ESP-IDF application makes an ESP32 device the microphone and speaker of an AI Agent voice conversation. The
device initiates the Agent call under its owner's standing Delegation, joins the Room, sends echo-cancelled microphone
audio to the Agent, and plays the Agent's voice. It uses only the OneSay component at `components/onesay` and contains
no GPIO, I2S, codec, BSP, AEC, Wi-Fi, or NVS code: your firmware provides echo-cancelled audio capture, speaker
playback, networking, trusted UTC time, and the bearer. Building requires no hardware; running requires a board,
network access, and an authorized OneSay environment.

## Device-initiated calls

Set `device_agent_profile` to `call`, the Environment's realtime AI Agent (the BOX-3 reference example reads this from
the NVS key `agent_prof`). The example calls
`onesay_esp32_device_agent_call_start` under the owner's standing Delegation and joins with
`onesay_esp32_device_agent_call_connect_audio`. The owner creates and revokes the standing Delegation with their own
Consent; the device never authorizes actions itself. Device-initiated calls must be enabled for your Environment;
otherwise calls fail with 403 `capability_not_enabled`.

Without `device_agent_profile`, the example prepares a general RTC audio connection with `onesay_esp32_rtc_prepare` and
joins with `onesay_esp32_rtc_connect_audio`, publishing the microphone under the join token's grants.

## Before you run it

- **Echo cancellation is required.** The Agent detects interruptions on the server, so speaker echo triggers false
  interruptions. Your capture callback must supply echo-cancelled PCM (for example AEC using the codec's loopback
  reference). Set `capture.echo_cancelled` to `true` only then; otherwise the example and SDK refuse to start
  (`ONESAY_ERR_AUDIO_CAPTURE`) before any network request. The SDK does not perform or validate AEC.
- **The Room holds only this device and the Agent.** The device plays every audio track in the Room. Set
  `room_device_and_agent_only` to `true` to confirm this; otherwise the example refuses to start.

## Sequence

One `app_main` run executes these steps and prints one content-free summary line:

1. `onesay_agent_call_configure`: your firmware hook. Its default returns `ONESAY_ERR_AUTH` before any Control or network
   activity. Configuration fails before any network call if media callbacks are incomplete, `capture.echo_cancelled` or
   `room_device_and_agent_only` is false, or a bound is too large.
2. `load_rtc_bearer`: loads a current short-lived Device bearer from your authorization flow (never the long-lived
   Device secret).
   - In a device-initiated call, the optional `load_device_secret` hook loads the long-lived Device secret once right
     before starting to publish the Device capability report (`onesay_esp32_control_publish_capabilities`), then erases
     the secret immediately. Reports stay fresh for 300 s, and Applications declaring required capabilities admit calls
     only against a fresh report (otherwise 409 `application_incompatible`).
   - Capability publish is best-effort: on failure, the result line carries `report_error` and `report_code` while the
     start proceeds. `ONESAY_AGENT_CALL_REPORT report_ms=<ms> error=<n>` logs publish duration separately from
     `start_ms`.
   - With optional `report_published_us` storage kept across calls, a publish newer than 240 s is reused
     (`ONESAY_AGENT_CALL_REPORT cached age_s=<s>`).
3. Start or prepare the RTC session:
   - **Device-initiated (`device_agent_profile` set):** calls `onesay_esp32_device_agent_call_start` with the
     microphone Source under the owner's standing Delegation. A 202 (Room preparing) or retryable 5xx backs off and
     retries with a fresh idempotency key: initial wait is `retry_after_ms` (if provided) or 100 ms, doubling up to 5 s
     plus 0–100 ms jitter, up to 9 attempts.
   - **General RTC connection (`device_agent_profile` unset):** calls `onesay_esp32_rtc_prepare` with your
     `rtc_connection` input. On 202, if optional `renew_rtc_connection` is supplied, the example retries up to 6 times
     with a fresh idempotency key and Delegation; retryable 5xx responses retry with the same key.
4. Connect audio via `onesay_esp32_device_agent_call_connect_audio` (or `onesay_esp32_rtc_connect_audio`) with
   `require_echo_cancelled` set. Thin forwarders around your capture and render callbacks count frames and timing
   without adding threads, queues, copies, or resampling.
5. Wait up to 60 s for `CONNECTED`. After join, LiveKit subscribes the Agent's audio automatically under the join
   token's `canSubscribe` grant with no extra Control API requests.
6. Active call loop (polled every 100 ms). The example sets no call time limit of its own; the call continues until:
   - `end_requested` returns `true` (for example, a button press);
   - the Agent is silent for `agent_idle_end_ms` after speaking (`0` by default, disabled);
   - a capture or render failure occurs;
   - LiveKit ends the connection. During `RECONNECTING`, the call waits and resumes automatically once reconnected
     (button presses still end the call, and idle timing pauses while reconnecting). When LiveKit reports a terminal
     failure (such as `"Participant Removed"` or `"Room Closed"`), the end reason is `ended` with `failure_reason` from
     `onesay_esp32_rtc_read_failure`. Reconnect uses the join token; once expired or after call termination, start a
     new call.
7. `onesay_esp32_rtc_close` (up to three attempts).
8. `onesay_agent_call_wait_next_call`: optional hook invoked after the result line. Return `true` to start the next
   call (for example, on button press); the default returns `false` so `app_main` exits after one call. If an RTC
   session remains retained after cleanup, `app_main` exits instead of reusing it.

The bearer is erased immediately after connecting audio. Heap is recorded at start, connect, and end, alongside the
main task stack high-water mark.

## Barge-in

Call `onesay_agent_call_mark_barge_in` from your button or local voice detector while the call is active when the user
speaks over the Agent. The first mark while Agent audio is playing is timed; the Agent counts as stopped after 300 ms
of no speaker audio (`barge_in_stop_ms`). If silence frames continue arriving with no gap, barge-in reports
`not_observed`.

## The result line

`ONESAY_AGENT_CALL {json}` reports:

- step states and SDK error codes;
- end reason: `button`, `agent_idle`, `media_failure`, `disconnected`, `ended`, or `setup_failure`;
- `failure_reason` (with `ended` only): LiveKit's failure string, such as `"Room Closed"`;
- `server_error` (when a service step fails): public error code, such as `"delegation_required"`;
- `call_state` and `end_reason` (on non-local termination of a device-initiated call): read once via
  `onesay_esp32_device_agent_call_read`. `call_state` is `starting`, `ready`, `executing`, `ended`, or `none`;
  `end_reason` is `budget_exceeded`, `quota_exceeded`, `delegation_revoked`, `delegation_required`, `grant_missing`,
  `horizon`, `ended`, or `not_joined`;
- audio counters: `render_ms`, `audible_render_ms`, `longest_render_run_ms`, and `first_audible_ms` (milliseconds from
  audio connect to the first non-silent speaker write, or `null` if never heard);
- barge-in result and `barge_in_stop_ms`;
- heap and stack measurements.

The summary line never contains IDs, endpoints, credentials, or audio.

A call passes when it connects, plays more than 2 s of non-silent Agent audio (`audible_render_ms`), stops the Agent
within 4 s on barge-in (unless `barge_in_optional` is set), and closes cleanly with no errors.

## Build

An example is a template. Copy it to a new directory and put the SDK at `components/onesay`.

In a terminal where ESP-IDF 6.0.2's environment is active, run:

```bash
cd ~
[ -d onesay-esp32-sdk ] || git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git
[ -d ~/my_app ] || cp -r onesay-esp32-sdk/examples/agent_call ~/my_app
[ -d ~/my_app/components/onesay ] || git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_app/components/onesay
cd ~/my_app
python -m pip install idf-component-manager==3.1.2
```

This installs `idf-component-manager` 3.1.2 (older versions such as 3.0.3 fail to resolve RTC dependencies). The firmware builds for Production by default: select `ONESAY_ENVIRONMENT_PRODUCTION` in your configuration to use the SDK's built-in addresses. For another regional node, append `CONFIG_ONESAY_CUSTOM_CONTROL_API_URL` and `CONFIG_ONESAY_CUSTOM_REALTIME_URL` to `sdkconfig.defaults` before `idf.py set-target` and select `ONESAY_ENVIRONMENT_CUSTOM`. Once either URL is set, `CONFIG_ONESAY_CUSTOM_ENVIRONMENT` is enabled and the build checks that both settings are valid.

Your firmware provides `onesay_agent_call_configure` in its own component (for example `components/my_board`); until it does, the default
returns `ONESAY_ERR_AUTH` and nothing connects. To make more than one call per boot, also implement `onesay_agent_call_wait_next_call`.

**RTC requires PSRAM.** This example builds without PSRAM enabled, and requires your board defaults to enable PSRAM at runtime.

The defaults are size optimization, 1 ms FreeRTOS ticks, a 20 KiB main task stack, WARN logging, and `partitions.csv`:
`nvs` at `0x9000` (`0x6000`), `phy_init` at `0xf000`, and a `0x1F0000` (1.9 MiB) factory app partition at `0x10000`.
With a board layer adding Opus and echo cancellation, the image exceeds ESP-IDF's 1500 KiB single-app table, so keep
at least a `0x1F0000` app partition (or 3 MB for `box3_agent_call`). Append your board settings as a third defaults file
and build with ESP-IDF 6.0.2:

```text
idf.py -D SDKCONFIG_DEFAULTS="components/onesay/sdkconfig.rtc.defaults;sdkconfig.defaults;sdkconfig.board" set-target esp32s3
idf.py build
```

Without a separate board file, run `idf.py set-target esp32s3` directly: `CMakeLists.txt` loads the first two defaults files.

## Run

Flash with `idf.py -p <port> flash monitor`. Keep serial logs at `WARN` so endpoints and identifiers are not logged.
Each run is metered against your account's Agent allowance by actual usage.
