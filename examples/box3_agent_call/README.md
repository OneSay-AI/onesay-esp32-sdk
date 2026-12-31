# ESP32-S3-BOX-3 AI Agent call: a reference example

[English](README.md) | [简体中文](README.zh-CN.md)

This reference example adds an ESP32-S3-BOX-3 board layer on top of [`examples/agent_call`](../agent_call), turning the board into the microphone and speaker of a OneSay AI Agent. See the [Quickstart](../../docs/QUICKSTART.md) for a step-by-step walkthrough.

**Reference example only — not product support for this board.** Audio tuning and hardware quality remain the responsibility of your firmware.

**Espressif chips only.** This example depends on Espressif components (`esp-sr`, `esp_codec_dev`) fetched at build time under Espressif's own terms, which restrict use to Espressif products.

## What the board layer adds

- Microphone capture with acoustic echo cancellation against speaker playback
- Speaker output
- Wi-Fi connectivity
- Trusted UTC time (SNTP)
- NVS credential storage

## Configuration

All endpoints, identities, and audio volume come from NVS configuration rather than source code. Never embed secrets in firmware.

Create a local `nvs.csv` outside any repository from `nvs.example.csv` (never commit the filled file):

```bash
cp nvs.example.csv nvs.csv
# Replace every placeholder in nvs.csv, then:
python make_nvs.py nvs.csv nvs.bin
python -m esptool --chip esp32s3 write-flash 0x9000 nvs.bin
```

Run these commands in an active ESP-IDF terminal. `make_nvs.py` invokes ESP-IDF's `nvs_partition_gen.py` for the `0x6000`-byte `nvs` partition in `partitions.csv`, rejecting remaining placeholders or invalid hex `dev_secret` values and removing `nvs.bin` on any failure.

NVS keys (`onesay_board` namespace):

| Key | Value |
| --- | --- |
| `wifi_ssid`, `wifi_pass` | Wi-Fi credentials; omit `wifi_pass` for an open network |
| `dev_secret` (binary) | Provisioned Device secret (hex-encoded), exchanged for a short-lived bearer and used in standing mode to publish the capability report (fresh for 300 s; reused for 240 s) |
| `dev_id`, `prj_id`, `penv_id`, `app_id` | Device, project, environment, and application IDs |
| `src_id` | Microphone Source ID |
| `agent_prof` (optional) | Agent profile for device-initiated calls under a standing Delegation: `call`, the Environment's realtime AI Agent (the one profile OneSay offers). When set, `room_id`, `rtc_app_sess`, `rtc_conn_dlg`, and `key_rtc_conn` are not required |
| `room_id`, `rtc_app_sess`, `rtc_conn_dlg`, `key_rtc_conn` | Room, AppSession, RTC connection Delegation, and Consent idempotency key (at least 8 characters); used only when `agent_prof` is unset |
| `environment` (optional) | `0` selects `ONESAY_ENVIRONMENT_CUSTOM` (mapped by character `'0'`; configure both URLs in `sdkconfig.defaults` before `idf.py set-target`); omitted or any other value selects Production (`ONESAY_ENVIRONMENT_PRODUCTION`) |
| `spk_volume` (optional) | `0` to `100` (default `70`) |
| `ntp_server` (optional) | SNTP time server (default `pool.ntp.org`) |
| `label_lang` (optional) | Language of the AI mark: `zh` (default), `en`, or `ja`; read only in a build that shows the mark |
| `mic_check` (optional) | Set to `1` to log microphone levels for 30 s and stop before networking |
| `barge_vad` (optional) | Set to `1` to time barge-ins locally for the call summary (off by default; server-side VAD interrupts the Agent) |

`python setup_codec_board.py` fetches `tempotian/codec_board` 1.0.2 from the ESP Component Registry, verifies its SHA-256 hash, and applies the ESP-IDF 6 patch (`patch` required on `PATH`).

**Plain-text NVS.** `make_nvs.py` generates an unencrypted NVS partition (`dev_secret` and `wifi_pass` are readable from flash). Enable ESP-IDF NVS encryption and flash encryption for production hardware.

**Board runtime behavior.** The board layer imposes no call time limit or idle timeout; calls run until the Agent finishes, the connection closes, or `BOOT` is pressed. The firmware builds with performance optimization (`CONFIG_COMPILER_OPTIMIZATION_PERF=y`). To enable per-second telemetry (`ONESAY_BOARD_UPLINK` and `ONESAY_BOARD_LEVEL`), set `CONFIG_BOX3_BOARD_DIAGNOSTICS=y` in `sdkconfig.defaults` before `idf.py set-target`.

**Ready chime.** After connecting, the microphone transmits silence until the Agent's first audio reaches the speaker (up to 75 s), then plays a short chime signaling you can speak. Keep `spk_volume` below echo-canceller reference clipping.

**The AI mark.** The board can say on its screen, during every call, that the voice is an AI's: `AI生成语音`, `AI-generated voice`, or `AI生成音声`. Rules in some places require it. One line in `sdkconfig.defaults`, set before `idf.py set-target`, decides:

- `CONFIG_ONESAY_AI_VOICE_LABEL="on"`: the mark is lit from before the board connects until the call is over. A board whose screen does not start makes no call and prints the reason.
- `CONFIG_ONESAY_AI_VOICE_LABEL="off"`: the screen stays dark.

Without the line the example builds as with `"off"`, and the build and the start log say so. Any other value stops the build. The program cannot detect a broken screen or cable, so look at the screen once on each board.

## Build and run

In an active ESP-IDF 6.0.2 terminal (see Espressif's [Get Started guide for v6.0.2](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32s3/get-started/index.html)), copy the example and build for Production:

```bash
cd ~
[ -d onesay-esp32-sdk ] || git clone --branch v0.2.0 https://github.com/OneSay-AI/onesay-esp32-sdk.git
[ -d ~/my_call ] || cp -r onesay-esp32-sdk/examples/box3_agent_call ~/my_call
[ -d ~/my_call/components/onesay ] || git clone --branch v0.2.0 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_call/components/onesay
cd ~/my_call
python -m pip install idf-component-manager==3.1.2
python setup_codec_board.py
idf.py set-target esp32s3
idf.py build
idf.py -p <port> flash monitor
```

When the NVS `environment` key is omitted, the firmware uses OneSay's built-in Production endpoints. To connect to another regional node, append `CONFIG_ONESAY_CUSTOM_CONTROL_API_URL` and `CONFIG_ONESAY_CUSTOM_REALTIME_URL` to `sdkconfig.defaults` before `idf.py set-target` and write `0` to the NVS `environment` key.

Keep serial logs at `WARN` so endpoints and identifiers are not logged.

### Multiple calls with BOOT

With `agent_prof` set, each call prints `ONESAY_AGENT_CALL {json}` followed by `ONESAY_BOARD_NEXT_CALL press BOOT to start the next call`. Press **BOOT** during a call to hang up (`"end":"button"`), and press **BOOT** again to start the next call without resetting (Wi-Fi, NVS, and audio codec stay active). Reset the board if Wi-Fi/NTP fails or an RTC session cannot be released. A `mic_check` run stops after one check.

## When the board does not join Wi-Fi

After 30 s without an IP address, `ONESAY_BOARD_CONFIG` reports `"network":3` and prints one sanitized scan line (never SSID or password):

`ONESAY_BOARD_WIFI_FAIL {"scan":"ok","ssid_found":true,"access_points":1,"channel":6,"authmode":"WPA2_WPA3_PSK","rssi":-58,"threshold":"WPA2_PSK","associated":false,"disconnects":6,"reason":15,"first_reason":2,"reasons":[2,15],"pass_len":9,"max_tx_qdbm":80,"reset":"USB","hint":"check_password"}`

`reason` is the last ESP-IDF disconnect reason, `first_reason` the first, `reasons` the first four distinct reasons, `threshold` the minimum security mode (WPA2), `pass_len` the password length, `max_tx_qdbm` the TX power limit in 0.25 dBm units (`80` = 20 dBm), and `reset` the last reset cause (`BROWNOUT` points to power supply issues).

| `hint` | What to check |
|---|---|
| `ssid_not_found_on_2_4_ghz` | Network not visible on 2.4 GHz (ESP32-S3 is 2.4 GHz only): enable 2.4 GHz, verify `wifi_ssid` case, move closer |
| `check_password` | Handshake failed: verify `wifi_pass` |
| `security_mode` | Router `authmode` is weaker than `threshold`: use WPA2 or WPA2/WPA3 |
| `weak_signal` | Signal too weak (`rssi`): move closer |
| `no_ip_address` | Associated with no IP address: check router DHCP and device filters |
| `no_auth_reply` | Network visible (`ssid_found` true) with no auth/assoc reply: check router MAC filters, antenna, and USB power/cable |
| `see_reason` | Look up `reasons` in ESP-IDF's `wifi_err_reason_t` (`esp_wifi_types_generic.h`) |
