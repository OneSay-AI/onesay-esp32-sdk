# Quickstart: AI Agent call on ESP32-S3-BOX-3

[English](QUICKSTART.md) | [简体中文](QUICKSTART.zh-CN.md)

Turn an ESP32-S3-BOX-3 into the microphone and speaker of a OneSay AI Agent using the [`examples/box3_agent_call`](../examples/box3_agent_call) reference example.

## How it works

1. As the account owner, you create a **Device** (with its microphone **Source**) and grant it a one-time **standing Delegation**.
2. The board calls `onesay_esp32_device_agent_call_start` with the Agent profile `call` (`agent_prof` in NVS) and joins its dedicated Room via `onesay_esp32_device_agent_call_connect_audio`.
3. OneSay dispatches the AI Agent into that Room. LiveKit subscribes the Agent's audio automatically under the join token's grants, the board plays a ready chime, and two-way voice begins.

## Prerequisites

- An **ESP32-S3-BOX-3** and a USB cable.
- **ESP-IDF v6.0.2** installed via Espressif's [Get Started guide for v6.0.2](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32s3/get-started/index.html), with its shell environment active (`. $IDF_PATH/export.sh`, or `export.ps1` / `export.bat` on Windows).
- **`idf-component-manager==3.1.2`** (`python -m pip install idf-component-manager==3.1.2`) and `patch` on `PATH` (for `setup_codec_board.py`).
- A **OneSay account and project** with an Agent allowance and device-initiated calls enabled.

## 1. Provision the device and standing Delegation

In the OneSay Console or through the [OneSay API](https://developers.onesay.com/docs/reference/api/):

1. Create a **Device** and note its `dev_id`, `prj_id`, `penv_id`, `app_id`, microphone Source ID (`src_id`), and single-use provisioning code.
2. Exchange the single-use provisioning code once via `POST /device-provisioning/exchange` (with an `Idempotency-Key` header) or `onesay_esp32_control_exchange_provisioning` in firmware, and save the returned Device secret.
3. Hex-encode the Device secret string for NVS:

   ```bash
   python -c "import sys; print(sys.argv[1].encode().hex())" "$SECRET"
   ```

4. Create a standing Delegation for the Device as its owner (`POST /devices/{device_id}/standing-delegations`, with owner Consent).

## 2. Clone and set up the project

In an active ESP-IDF 6.0.2 terminal, copy the reference example to a new directory outside this repository and install the SDK component:

```bash
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git
cd onesay-esp32-sdk
cp -r examples/box3_agent_call ~/my_call
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_call/components/onesay
cd ~/my_call
python -m pip install idf-component-manager==3.1.2
python setup_codec_board.py
```

`setup_codec_board.py` downloads `tempotian/codec_board`, verifies its SHA-256 hash, and applies the ESP-IDF 6 compatibility patch.

**Regional endpoints (optional):** The firmware uses OneSay's built-in Production endpoints (`ONESAY_ENVIRONMENT_PRODUCTION`) by default when the NVS `environment` key is omitted. To connect to another regional node, append its URLs to `sdkconfig.defaults` before `idf.py set-target` and write `0` to the NVS `environment` key:

```text
CONFIG_ONESAY_CUSTOM_CONTROL_API_URL="https://..."
CONFIG_ONESAY_CUSTOM_REALTIME_URL="wss://..."
```

Do not change them later with `idf.py menuconfig` — modifying `sdkconfig` re-solves dependencies without the SDK manifest. To change custom URLs, delete `sdkconfig`, `dependencies.lock`, and `build`, update `sdkconfig.defaults`, and run `idf.py set-target esp32s3` again.

## 3. Configure and flash NVS

The example reads credentials, Wi-Fi settings, and the Agent profile from the `onesay_board` NVS namespace. Copy `nvs.example.csv` to `nvs.csv` (never commit `nvs.csv` — it holds secrets in plain text), fill in your Wi-Fi credentials, hex-encoded `dev_secret`, IDs (`dev_id`, `prj_id`, `penv_id`, `app_id`, `src_id`), and add your Agent profile row:

```csv
agent_prof,data,string,call
```

`call` is the Agent profile of your Environment's realtime AI Agent, the one profile OneSay offers; another value is refused with `resource_not_found`. When `agent_prof` is set, `room_id`, `rtc_app_sess`, `rtc_conn_dlg`, and `key_rtc_conn` are not required.

Generate and flash the NVS partition:

```bash
python make_nvs.py nvs.csv nvs.bin
python -m esptool --chip esp32s3 write-flash 0x9000 nvs.bin
```

`make_nvs.py` validates that no placeholder values remain and that `dev_secret` is valid hex; on error it removes `nvs.bin` so a subsequent flash fails safely. For production hardware, enable ESP-IDF NVS encryption and flash encryption.

## 4. Board configuration summary

The example defaults include:

| Setting | Value | Purpose |
| --- | --- | --- |
| App partition | 3 MB (`partitions.csv`) | Fits the audio and echo-cancellation firmware (~2.1 MB) |
| Main task stack | 20 KiB | Runs Control API TLS handshakes |
| RTC signaling stack | 8 KiB (`ONESAY_RTC_SIGNALING_TASK_STACK_SIZE`) | Handles LiveKit signaling frames |
| PSRAM | Enabled (`CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y`) | Holds encoder stacks and keeps realtime audio scheduling steady |
| Serial log level | `WARN` | Prevents logging endpoints or identifiers while printing structured summary lines |

Adjust speaker volume via the optional NVS `spk_volume` key (`0`–`100`, default `70`). Keep the speaker level below reference clipping for clean echo cancellation.

## 5. Build, flash, and talk

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p <port> flash monitor
```

1. On boot, the board joins Wi-Fi, syncs trusted UTC time, publishes its capability report, and initiates the AI Agent call.
2. **Wait for the chime, then speak.** Until the Agent's first audio arrives (up to 75 s), the microphone sends silence to prevent unreceived speech.
3. **Press `BOOT` to hang up** (`"end":"button"`). After the call summary prints, **press `BOOT` again** to start the next call without resetting the board.

Each call prints one content-free JSON summary line:

```text
ONESAY_AGENT_CALL {json}
```

It reports step statuses, end reason, `first_audible_ms`, render counters, barge-in timing, and heap/stack metrics without IDs, credentials, or audio.

## Troubleshooting

| Symptom | Likely cause and fix |
| --- | --- |
| Refuses to start before networking | Incomplete configuration or missing NVS keys — check `ONESAY_BOARD_CONFIG {json}` (`missing_keys`) |
| Wi-Fi fails after 30 s | Read `ONESAY_BOARD_WIFI_FAIL {json}` (`hint`, `reasons`, `rssi`) — see [`examples/box3_agent_call/README.md`](../examples/box3_agent_call/README.md) |
| Refused at start with `server_error` | `resource_not_found`: check the Agent profile (`agent_prof` is `call`) and that the board has an active microphone Source. Other codes: check standing Delegation, capability freshness, or project allowance via the code in `server_error` |
| Connected but no Agent audio | Verify standing Delegation, and check `spk_volume` |
| Call ends with `end_reason` | OneSay ended the call (for example `budget_exceeded`, `delegation_revoked`, or `quota_exceeded`); press `BOOT` to start a new call once resolved |

## Next

- [ESP32-S3-BOX-3 reference example README](../examples/box3_agent_call/README.md)
- [Board-agnostic `agent_call` example](../examples/agent_call/README.md)
- [Component reference](COMPONENT.md)
- [OneSay API Reference](https://developers.onesay.com/docs/reference/api/)
- [OneSay JavaScript SDK](https://github.com/OneSay-AI/onesay-js-sdk)
