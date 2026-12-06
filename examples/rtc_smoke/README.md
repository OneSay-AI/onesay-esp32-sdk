# RTC smoke example

[English](README.md) | [简体中文](README.zh-CN.md)

This ESP-IDF application is an end-to-end smoke test of the OneSay SDK on a
device: one Task voice session, then one RTC audio session with a packet. It
uses only the OneSay component at `components/onesay`, plus the `voice_button`
Task example's callable flow, reused byte-for-byte. It runs on an ESP32-S3
board with PSRAM. It contains no GPIO, I2S, codec, BSP, AEC, Wi-Fi or NVS code;
those are provided by your firmware. Building needs no hardware; running it needs
a board, a network and a OneSay environment you are authorized to use.

## Sequence

One `app_main` run executes these steps and then prints one content-free line:

1. `onesay_rtc_smoke_configure`: your firmware hook. Its default returns
   `ONESAY_ERR_AUTH` before any Control or network activity.
2. A trusted UTC check (system clock not earlier than 2026-01-01).
3. Task: `onesay_voice_button_init` and `onesay_voice_button_connect`, which
   loads the Device credential through your firmware's secure-store callbacks,
   exchanges it, obtains a ticket and opens Task WSS. Bounded
   `onesay_voice_button_step` ticks then join, open the signal, create the
   dictation Task and stream 25 frames of deterministic synthetic PCM, paced in
   real time, or your firmware's own audio when `task_audio` is set. The step
   finishes on the actual `task.completed` event, or on `task.cancelled` when
   your firmware selects cancel. Result text is never printed and is erased before
   `onesay_voice_button_close`.
4. RTC, only after Task release succeeds: obtain the short-lived bearer (see
   [RTC bearer](#rtc-bearer)), call `onesay_esp32_rtc_prepare`, then `onesay_esp32_rtc_connect_audio` with a
   synthetic capture and a counting render sink. Then poll
   `onesay_esp32_rtc_read_binding` until the state is CONNECTED and the SDK
   has pulled at least 1 s of capture. Each poll also reads
   `onesay_esp32_rtc_read_media_status`; a reported capture start or render
   open failure, such as `ONESAY_ERR_RESOURCE_BUSY`, fails that step with the
   unchanged error. Next, call
   `onesay_esp32_rtc_configure_packet_policy` once with your local packet
   configuration (no Control request: the join token's `canPublishData` is the
   grant, as in LiveKit) and `onesay_esp32_rtc_send_packet` once with a fixed
   19-byte payload. Finally,
   call `onesay_esp32_rtc_close`, with at most three attempts.
5. Heap is measured at start, after Task, during RTC and at the end. The main
   task's stack high-water mark is recorded.

Synthetic capture supplies exactly the requested 16 kHz mono s16le samples,
using the ramp `((n % 256) * 256) - 32768`. It is paced to real time within the
40 ms callback budget. The render sink accepts every decoded format the SDK may
deliver and only counts frames. A counted frame means
that this sink accepted it, not that anyone heard it.

## Configure your firmware boundary

Provide a strong `onesay_rtc_smoke_configure`. Before it returns `ONESAY_OK`,
the network must be up and trusted UTC must be set. Do not hardcode secrets.
Fill `onesay_rtc_smoke_config_t`:

- `select_task_delegation` (optional): when `signal.open` needs a Delegation
  bound to the Device's real participant, this callback is called once after
  `room.joined` and before `signal.open`. It receives the participant ID and
  writes the delegation ID. The smoke loop pauses meanwhile, so wait no longer
  than `wait_ms`. NULL keeps the flow unchanged.
- `authorization_wait_ms`: the bound passed as `wait_ms` to
  `select_task_delegation`. 0 selects 35 s. A value above 44 s fails the run at
  configure.
- `task`: the existing `onesay_voice_button_config_t` fields. These are the
  Control and WebSocket configuration with a verified certificate or bundle,
  the secure Device credential load/erase callbacks, Source/Room IDs, message
  IDs and `task_input.input_id`. The smoke sets `read_audio`, `board_context`,
  `wait` and `consume_result` itself. It also defaults `websocket.now` from the
  system clock.
- `task_audio` (optional) and `task_audio_context`: a firmware Task audio source
  with `read_audio`'s contract (16 kHz mono s16le; zero samples and `finished`
  false mean not yet due, so the source paces itself). A dictation Task needs
  real speech to reach a final; the synthetic ramp is not speech. The whole
  Task phase (join, open, the audio and the final) must end within
  `ONESAY_RTC_SMOKE_TASK_TICKS` steps of `ONESAY_RTC_SMOKE_TICK_MS`, about
  60 s, so keep the source well under that. With a
  source, `task_stream` passes when the source reports `finished` after at
  least one frame. NULL keeps the 25 synthetic frames.
- Optional `task_cancel_message_id` (and delegation) to exercise cancel
  instead of the final result.
- `rtc_control`: the Control configuration for the RTC owner. Its
  `next_idempotency_key` callback must return the original key for
  `createRTCConnection`, Consent-bound where a delegation applies. Audio connect
  and local packet configuration make no Control request.
- Exactly one RTC bearer source, described in [RTC bearer](#rtc-bearer):
  `rtc_bearer_from_device_credential = true`, or a `load_rtc_bearer`
  callback. Setting neither or both fails the `rtc_bearer` step with
  `ONESAY_ERR_AUTH` before any RTC request.
- `rtc_connection`, `rtc_connection_delegation_id`, `rtc_source_id` and
  `rtc_packet_config`, your local packet configuration (up to 8 `app.*` send
  topics). `rtc_packet_topic` must be one of them. `rtc_packet_destination` is
  one LiveKit participant identity, or NULL to send to every participant of the
  Room, as LiveKit does.
- `rtc_require_render`: set this only when an authorized peer publishes audio
  into the Room. Otherwise the render step is `SKIPPED`, unless the SDK reports
  a render open failure.

## RTC bearer

The RTC owner never exchanges a Device secret; it takes a caller bearer. The
smoke supplies one of two ways:

- **Device credential chain** (`rtc_bearer_from_device_credential = true`).
  The `rtc_bearer` step initializes the RTC Control owner, loads the Device
  secret once through the same `task.credentials.load` callback that the Task
  phase uses, and sends it only as the `Authorization` of one
  `exchangeDeviceAccessToken` request (`POST /v1/device-access-tokens`, body
  `{}`) through the public `onesay_esp32_control_request`. The secret is erased
  whatever the outcome. A strict reader accepts only the canonical
  `{"data":{"access_token","token_type":"Bearer","expires_at"}}` envelope and
  copies out only the compact token. That short-lived Device access token is
  the only bearer the RTC owner receives. The credential store's `erase`
  (factory reset) is never called. The SDK gives each `exchangeDeviceAccessToken`
  exchange its own fresh Idempotency-Key, reused only for that exchange's one
  transport retry, and never calls the `rtc_control` key callback for it; the
  callback returns the original Consent-bound key for each RTC operation (see
  `docs/COMPONENT.md`). `rtc_control` must name the same
  environment, Device, Project and Environment IDs as `task.control`;
  otherwise the step fails with `ONESAY_ERR_AUTH` before the secret is loaded,
  so the secret never reaches another scope's Control host.
- **firmware callback** (`load_rtc_bearer`). It supplies a current short-lived
  Device/AppSession bearer from your firmware's own authorization flow. Never supply
  the long-lived Device secret or a Platform, Provider or LiveKit secret.

Either way, the owner's Delegation and Consent and the Device's delegated
AppSession already exist. The owner creates the Delegation and decides the
Consent requests. The Device creates its AppSession under that Delegation with
`createAppSession`. `rtc_connection.app_session_id` and
`rtc_connection_delegation_id` name them. The smoke creates none of them, and
the server checks them again on every request.

IDs, selectors, local checks and successful callbacks confer no authority.
Server Grant, Consent, Delegation and quota checks apply equally to clients that
bypass this SDK.

## Build

An example is a template. Copy it to a new directory and put the SDK at `components/onesay`.

In a terminal where ESP-IDF 6.0.2's environment is active, run:

```bash
cd ~
[ -d onesay-esp32-sdk ] || git clone --branch v0.1.11 https://github.com/OneSay-AI/onesay-esp32-sdk.git
[ -d ~/my_app ] || cp -r onesay-esp32-sdk/examples/rtc_smoke ~/my_app
cp onesay-esp32-sdk/examples/voice_button/main/voice_button.c onesay-esp32-sdk/examples/voice_button/main/voice_button.h ~/my_app/main/
[ -d ~/my_app/components/onesay ] || git clone --branch v0.1.11 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_app/components/onesay
cd ~/my_app
python -m pip install idf-component-manager==3.1.2
```

This installs `idf-component-manager` 3.1.2 (older versions such as 3.0.3 fail to resolve RTC dependencies). The firmware builds for Production by default: select `ONESAY_ENVIRONMENT_PRODUCTION` in your configuration to use the SDK's built-in addresses. For another regional node, append `CONFIG_ONESAY_CUSTOM_CONTROL_API_URL` and `CONFIG_ONESAY_CUSTOM_REALTIME_URL` to `sdkconfig.defaults` before `idf.py set-target` and select `ONESAY_ENVIRONMENT_CUSTOM`. Once either URL is set, `CONFIG_ONESAY_CUSTOM_ENVIRONMENT` is enabled and the build checks that both settings are valid.

**RTC requires PSRAM.** This example builds without PSRAM enabled, and requires your board defaults to enable PSRAM at runtime. The standalone image is about 1.2 MB and fits the 1500 KiB partition table here; with a board's audio and Wi-Fi layer added, use a larger partition table (for example 1.9 MiB or 3 MB).

The project's `CMakeLists.txt` loads `components/onesay/sdkconfig.rtc.defaults`
before its own `sdkconfig.defaults`. These defaults use the 1500 KiB single-app
partition table, size optimization (`-Os`, so a firmware component with Wi-Fi still
fits that table), 1 ms FreeRTOS ticks, a 20 KiB main task stack and WARN logging.
Board settings such as flash size, PSRAM and console are yours: append them as a
third defaults file and keep the first two. Build with
the pinned ESP-IDF 6.0.2 toolchain:

```text
idf.py set-target esp32s3
idf.py build
```

## Flash and run

Flash the built firmware to your board with `idf.py -p <port> flash monitor`.
The run prints one content-free summary line with the result of each step; it
never prints credentials, tickets, network identifiers or result text. Keep
serial logs at WARN so the SDK, ESP-IDF and network stack do not log endpoints
or identifiers.
