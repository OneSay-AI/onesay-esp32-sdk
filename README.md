<picture><source media="(prefers-color-scheme: dark) and (max-width: 600px)" srcset="assets/banner-dark-640.png"><source media="(prefers-color-scheme: light) and (max-width: 600px)" srcset="assets/banner-light-640.png"><source media="(prefers-color-scheme: dark)" srcset="assets/banner-dark-1280.png"><img alt="OneSay ESP32 SDK: realtime voice for ESP-IDF firmware" src="assets/banner-light-1280.png" width="100%"></picture>

# OneSay ESP32 SDK

Add OneSay voice to ESP-IDF firmware: voice tasks over WebSocket, realtime RTC audio, and device-initiated AI Agent conversations.

**Preview** · ESP-IDF 6.0.2 · ESP32-S3 · Contract Protocol 5 · [English](README.md) | [简体中文](README.zh-CN.md)

> APIs may change while this SDK is in preview.

**Espressif chips only.** OneSay's source is licensed under Apache-2.0. At build time, ESP-IDF fetches Espressif components (including closed-source binaries such as `esp_peer`) under Espressif's terms, which restrict use to Espressif products. See [License](#license).

## Features

| Capability | Summary |
| --- | --- |
| Voice tasks | TLS WebSocket task client with ordered events, acknowledgements, reconnect replay, and explicit overflow handling |
| RTC audio | Join a Room, publish 16 kHz mono PCM from your capture callback, and receive decoded audio in your render callback (8, 12, 16, 24, or 48 kHz, mono or stereo) |
| RTC data, streams & RPC | Local configuration for Room packets, incoming streams, and RPC handlers authorized by the join token's grants |
| AI Agents | Start device-initiated Agent calls under an owner's standing Delegation so the device acts as the Agent's microphone and speaker |
| Control API | Contract Protocol 5 client for device provisioning, token exchange, and device capability reporting |

Enable RTC with `CONFIG_ONESAY_RTC_ENABLED`. Public headers expose OneSay types only.

## What your firmware provides

This SDK is a protocol and connectivity component with no I2S, GPIO, DMA, codec, NVS, or Wi-Fi drivers. Your firmware provides:

- **Audio capture and playback**, including hardware acoustic echo cancellation (AEC) and gain tuning.
- **Secure credential storage** for the provisioned Device secret.
- **Wi-Fi connectivity and trusted UTC time** (SNTP) before connecting.

## Requirements

- **ESP-IDF v6.0.2 exactly.** Follow Espressif's [Get Started guide for v6.0.2](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32s3/get-started/index.html). Other ESP-IDF versions are rejected at build time, and link-time optimization (LTO) is not supported. Run every `python` and `idf.py` command in an active ESP-IDF shell (`. $IDF_PATH/export.sh`, or `export.ps1` / `export.bat` on Windows).
- **`idf-component-manager==3.1.2`.** Install before `idf.py set-target`: `python -m pip install idf-component-manager==3.1.2`.
- **ESP32-S3 with PSRAM** for RTC (ESP32-P4 is declared as a target).
- **Mandatory TLS certificate verification.** Control API and WebSocket connections require ESP-IDF's certificate bundle (`esp_crt_bundle_attach`) or a pinned server certificate, and RTC verifies TLS with the certificate bundle. Add both lines to `sdkconfig.defaults`:

  ```text
  CONFIG_MBEDTLS_HAVE_TIME=y
  CONFIG_MBEDTLS_HAVE_TIME_DATE=y
  ```

  Certificate verification cannot be disabled (`CONFIG_ESP_TLS_INSECURE` and `CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY` fail the build). After editing `sdkconfig.defaults`, run `idf.py fullclean` or remove `sdkconfig` so changes take effect.
- **OneSay account and project.** Built-in Production endpoints (`ONESAY_ENVIRONMENT_PRODUCTION`) are used by default with no URL configuration (`CONFIG_ONESAY_REGION_PRIMARY`). Select `CONFIG_ONESAY_REGION_CELL2=y` under Kconfig (`OneSay -> OneSay Production region`) before `idf.py set-target` to compile the `cell2` endpoints (`https://api.onesay.cloud/v1` and `wss://realtime.onesay.cloud/v1`) from `onesay_esp32_regions.h` without including unselected region hosts. To connect to custom URLs instead, set `CONFIG_ONESAY_CUSTOM_CONTROL_API_URL` (`https://...`) and `CONFIG_ONESAY_CUSTOM_REALTIME_URL` (`wss://...`) in `sdkconfig.defaults` before `idf.py set-target` and select `ONESAY_ENVIRONMENT_CUSTOM`.

## Installation

Clone the component into `components/onesay` inside your ESP-IDF project (dependencies are resolved by the ESP-IDF Component Manager at build time):

```bash
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git components/onesay
```

This SDK is distributed via GitHub rather than the ESP Component Registry.

## Quick start

Each directory under `examples/` is a standalone project template. Copy an example into a new directory, add the SDK at `components/onesay`, and build for Production:

```bash
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git
cd onesay-esp32-sdk
cp -r examples/voice_button ~/my_voice
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_voice/components/onesay
cd ~/my_voice
python -m pip install idf-component-manager==3.1.2
idf.py set-target esp32s3
idf.py build
```

To target another regional node instead of Production, append its URLs to `sdkconfig.defaults` before running `idf.py set-target`:

```bash
cat >> sdkconfig.defaults <<'EOF'
CONFIG_ONESAY_CUSTOM_CONTROL_API_URL="<Control API URL>"
CONFIG_ONESAY_CUSTOM_REALTIME_URL="<Realtime URL>"
EOF
```

For a complete ESP32-S3-BOX-3 AI Agent call walkthrough, see the [Quickstart](docs/QUICKSTART.md).

Core entry points:

| Goal | Function |
| --- | --- |
| Publish device capabilities before audio | `onesay_esp32_control_publish_capabilities` |
| Stream PCM in a voice task | `onesay_client_write_audio`, `onesay_client_dispatch` |
| Start and join a device-initiated AI Agent call | `onesay_esp32_device_agent_call_start`, `onesay_esp32_device_agent_call_connect_audio` |
| Prepare and connect a general RTC audio session | `onesay_esp32_rtc_prepare`, `onesay_esp32_rtc_connect_audio` |
| Receive Agent audio | Automatic after join; LiveKit subscribes under the join token's grants and delivers PCM to your render callback |

## Examples

| Example | Description |
| --- | --- |
| [`examples/voice_button`](examples/voice_button) | Standalone voice task (dictation) template |
| [`examples/rtc_smoke`](examples/rtc_smoke) | End-to-end voice task and RTC audio session check |
| [`examples/agent_call`](examples/agent_call) | Board-agnostic device side of an AI Agent voice call |
| [`examples/box3_agent_call`](examples/box3_agent_call) | ESP32-S3-BOX-3 reference example combining `agent_call` with codec, AEC, Wi-Fi, SNTP, and NVS |

## Documentation

- [Quickstart: AI Agent call on ESP32-S3-BOX-3](docs/QUICKSTART.md)
- [Component reference](docs/COMPONENT.md)
- [OneSay Developer Portal & API Reference](https://developers.onesay.com)
- [Changelog](CHANGELOG.md)

## Security

Assume firmware binaries, symbols, protocols, and connection material can be inspected and reproduced. Client-side checks grant no authority; OneSay enforces all authorization, consent, delegation, and quota checks on the server.

Never embed platform or provider secrets in firmware, and never log real credentials.

To report a vulnerability, see [SECURITY.md](SECURITY.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).

## Contact

- SDK questions: `sdk@onesay.com`
- Security reports: `security@onesay.com` (see [SECURITY.md](SECURITY.md))

## License

OneSay's own source code is licensed under the Apache License 2.0. See [LICENSE](LICENSE) and [NOTICE](NOTICE).

Third-party software retains its own licenses and is listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), including the LiveKit ESP32 SDK and Espressif components. `esp_peer` (ICE/SRTP transport for RTC) is a closed-source Espressif binary restricted to Espressif products.
