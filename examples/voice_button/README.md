# Voice button example

[English](README.md) | [简体中文](README.zh-CN.md)

This Task-only ESP-IDF application uses the OneSay component as
`components/onesay`. Its application code includes only public OneSay headers.
It needs no GPIO, microphone driver or transport implementation of its own.

## Build

An example is a template. Copy it to a new directory and put the SDK at `components/onesay`.

In a terminal where ESP-IDF 6.0.2's environment is active, run:

```bash
cd ~
[ -d onesay-esp32-sdk ] || git clone --branch v0.1.11 https://github.com/OneSay-AI/onesay-esp32-sdk.git
[ -d ~/my_app ] || cp -r onesay-esp32-sdk/examples/voice_button ~/my_app
[ -d ~/my_app/components/onesay ] || git clone --branch v0.1.11 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_app/components/onesay
cd ~/my_app
python -m pip install idf-component-manager==3.1.2
```

This installs `idf-component-manager` 3.1.2 (older versions such as 3.0.3 fail to resolve RTC dependencies). The firmware builds for Production by default: select `ONESAY_ENVIRONMENT_PRODUCTION` in your configuration to use the SDK's built-in addresses. For another regional node, append `CONFIG_ONESAY_CUSTOM_CONTROL_API_URL` and `CONFIG_ONESAY_CUSTOM_REALTIME_URL` to `sdkconfig.defaults` before `idf.py set-target` and select `ONESAY_ENVIRONMENT_CUSTOM`. Once either URL is set, `CONFIG_ONESAY_CUSTOM_ENVIRONMENT` is enabled and the build checks that both settings are valid.

Build with the pinned ESP-IDF 6.0.2 toolchain:

```text
idf.py set-target esp32s3
idf.py build
```

The example directory is a template: it does not reach through `../..` to find
the SDK source. The component manifest keeps the exact Git WebSocket pin and the
Component Manager dependency checks; do not replace it with an unverified cached
component or registry version. Resolving a missing dependency may need network
access.

## Configure your firmware boundary

`main/voice_button.h` is an application example interface, not an additional
SDK or media/transport contract. Provide a strong implementation of
`onesay_voice_button_configure` in your firmware application, or use the callable
entrypoints directly from your firmware event loop. The default hook returns
`ONESAY_ERR_AUTH` before opening a connection. Supply:

- Secure Device credential load/erase callbacks. Register/claim the Device and
  persist its credential through the existing public Control API and your
  secure store; never hardcode a Device secret in source. Provider or Platform
  long-lived credentials never belong on this client.
- Expected Device, Project, Environment and Application IDs, an existing
  authorized Source/Room, and distinct `join_message_id`, `start_message_id`,
  `task_message_id` and `end_message_id` values with their counted lengths.
  Set `task_input.input_id` and its optional language (`""` means auto); the
  actual SignalStream ID comes from the server's signal-opened event. IDs and local
  capability state confer no authority. Server Grant/Consent/Delegation checks
  apply equally to third-party clients.
- An already available network, trusted system UTC, the public WebSocket
  timestamp callback, and a verified certificate or certificate bundle for
  both adapters. The example does not configure Wi-Fi or set the clock, and
  never disables certificate/hostname/date validation.
- A bounded PCM producer and bounded wait/yield callback. Input is 16 kHz,
  mono, signed 16-bit little-endian PCM. Capture, GPIO, I2S, codec, AEC and
  board tuning are provided by your firmware.
- Optionally a result consumer. It receives borrowed references to the
  example's bounded result copies; retain your own copy only if required and
  erase it when finished.

Control HTTP, ticket exchange, Task WSS, OSAF framing, sequence/ACK validation,
resume and replay use existing public OneSay SDK implementations. Your firmware does
not provide replacement HTTP or WebSocket transports.

## Drive one task

Zero-initialize caller-owned `onesay_voice_button_t` storage and serialize
all calls on the application thread. Keep the object, certificate memory,
ID/selector strings, credential store and board callback contexts alive until
close succeeds.

1. Call `onesay_voice_button_init` and then
   `onesay_voice_button_connect`.
2. Call `onesay_voice_button_step` from a bounded event loop. One tick
   polls at most one network message and consumes at most one PCM frame.
   A tick that receives a new binding returns after dispatch, before a
   dependent outgoing operation. Select any per-operation delegation using
   the actual server-assigned participant/resource IDs before the next tick;
   the optional selection remains untrusted and is checked by the server.
   In particular, after room-joined set `example.config.delegation_id` and
   its length for signal-open if the existing authorization flow selected a
   delegation. Pause the caller's loop while that selection is pending.
   Room-join and dictation Task-create use the SDK's typed public methods.
   Each is sent once, and dependent input waits for the corresponding server
   event. The example fixes this Task to `dictation.v1`, one primary signal
   input, natural formatting and automatic punctuation.
3. The existing SDK controls the lifecycle and replay ring. The example pauses
   capture while that ring is full. A producer returns zero samples with
   `finished=false` when input is temporarily unavailable; only
   `finished=true` ends input. Signal end waits for real ACK release
   of all retained frames.
4. Read `delta` and `final` result copies when available. The
   example copies IDs, revision and text before the dispatch queue erases its
   borrowed event. Each partial replaces the previous partial; a final has
   separate storage. Only the actual task-completed event sets
   `completed`.
5. Call `onesay_voice_button_close` after consuming results. It releases
   the native transport before deinitializing the SDK and erasing this
   example's PCM, replay/event storage and result copies. It does not erase
   your firmware's persistent Device credential or external copies.

For button cancellation, call `onesay_voice_button_cancel` only after
the real task-created event, with a fresh message ID and any per-call
delegation selection. Continue polling until the actual cancelled event.
A successful cancellation send alone does not mean the Task was cancelled.

A network error stops capture. Call `onesay_voice_button_reconnect`
explicitly only for the SDK's allowed recovery cases. The SDK performs bounded
backoff, obtains a new ticket, validates the resume checkpoint and replays
retained PCM. A send failure can occur after a frame was accepted into replay:
do not enqueue that same audio as a new frame. Server error/policy responses
do not trigger this example's network reconnect path.

If close fails, retain the same object and all its dependencies and retry
close; do not reinitialize or free it. A client state of DISCONNECTED alone
does not prove the native handle was released. The demonstration
`app_main` uses static storage, a finite tick budget and at most three
close attempts. Its retained-resource status is a cleanup requirement, not a
successful shutdown. Your supervisory code can call the example-local
`onesay_voice_button_retry_app_close` after this bounded demonstration returns;
it must keep the board/certificate/credential dependencies alive and serialize
that call with the application. The callable-entrypoint integration instead
retries `onesay_voice_button_close` on its own retained context.
`onesay_voice_button_clear_results` can explicitly erase the two
application copies before close without altering SDK state.
