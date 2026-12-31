# Third-party notices

This SDK's own source is licensed under Apache-2.0; see `LICENSE`. It includes the third-party files in part 1, and builds against the components in part 2, which are not in this repository.

**Espressif chips only.** Several components in part 2 are provided by Espressif under terms that allow use only with Espressif products, and some are closed-source libraries. A firmware built from this SDK contains them and is bound by those terms.

## 1. Included in this repository

### jsmn

- Upstream: https://github.com/zserge/jsmn at `25647e692c7906b96ffd2b05ca54c097948e879c`
- License: MIT, kept at `third_party/jsmn/LICENSE`
- Files: `third_party/jsmn/jsmn.h`, the upstream bytes with one normalized final line feed

### Adapted ESP-IDF, esp-protocols and Mbed TLS files

- Upstreams: https://github.com/espressif/esp-idf at `7101770dc6db2667b3c477cc31365dd1acd6db4e`, https://github.com/espressif/esp-protocols at `70bf122fc8bc74622dcf7e15233b5b2af9088df5`, https://github.com/espressif/mbedtls at `6cc42afad309e861f4c07e6f106e2ab14a9cb8e5`
- License: Apache-2.0, kept at `third_party/native_lifecycle/LICENSE`. `ssl_tls.c` is offered upstream as Apache-2.0 OR GPL-2.0-or-later; OneSay uses it under Apache-2.0
- Copyright: as stated at the top of each file
- Files and their upstream paths are listed in `third_party/native_lifecycle/UPSTREAM.json`
- Changes: OneSay changed these files for the connection lifetime of its TLS, HTTP and WebSocket connectivity. Each one says so at its top. They are not the upstream bytes

### Changes to the LiveKit ESP32 SDK

- Upstream: https://github.com/livekit/client-sdk-esp32 0.3.11 at `fbf09edf27a504d82119f730a35bf00fa287f7c1`
- License: Apache-2.0
- Files: `third_party/livekit_audio_name/audio-track-name.patch`, `third_party/livekit_rpc_reply_target/rpc-reply-destination.patch`, and `third_party/livekit_signal_reassembly/signal-reassembly.patch`. The patches are applied to the fetched upstream sources at build time; no separate fork is published

### BOX-3 example's screen (adapted ESP-BSP source)

- Upstream: `espressif/esp-bsp`, component `espressif/esp-box-3` 3.2.1.
- License: Apache-2.0, the same text as `third_party/native_lifecycle/LICENSE`.
- File: `examples/box3_agent_call/components/box3_board/box3_ai_label.c` holds
  the start order, pins and ILI9342C register table of its `bsp_display_new()`.
  OneSay adapted them: no LVGL, touch panel or sensors.
- `box3_ai_label_pictures.h` beside it holds three pictures of words, drawn with
  Montserrat and Noto Sans SC (SIL Open Font License 1.1). No font is included.

### Patch for codec_board (the board example)

- Upstream: `tempotian/codec_board` 1.0.2 (part 2)
- License: Espressif Modified MIT, for use with Espressif products
- Files: the 13-line `codec_board-idf6.patch`, which adds ESP-IDF 6 driver requirements

## 2. Fetched at build time, not in this repository

The ESP-IDF component manager downloads these from https://components.espressif.com or the named source, under each owner's terms. Read each component's own `LICENSE`. "Closed" means it includes prebuilt static libraries.

### Espressif Modified MIT: "for use EXCLUSIVELY with Espressif Systems products"

| Component | Version | Closed libraries | Use here |
| --- | --- | --- | --- |
| `espressif/esp_peer` | 1.5.7 | **Yes: the ICE agent and WebRTC transport** | RTC media and data transport |
| `espressif/esp_audio_codec` | 2.3.0 | Yes | Opus encode and decode |
| `espressif/esp_audio_effects` | 1.1.0 | Yes | Audio conversion |
| `espressif/esp_muxer` | 1.2.4 | Yes | Dependency of capture |
| `espressif/esp_capture` | 0.7.11 | No | Audio capture path |
| `espressif/gmf_core` | 0.7.10 | No | Capture pipeline |
| `espressif/gmf_audio` | 0.7.2 | No | Capture pipeline |
| `espressif/gmf_video` | 0.7.1 | No | Dependency, not used for audio |
| `espressif/media_lib_sal` | 1.0.2 | No | Platform layer |
| `tempotian/av_render` | 0.9.1 | One colour library, not linked for audio | Audio render path |
| `tempotian/media_lib_utils` | 0.9.0 | No | Platform layer |
| `tempotian/codec_board` | 1.0.2 | No | Board example only |

### ESPRESSIF MIT: "for use on all ESPRESSIF SYSTEMS products"

| Component | Version | Closed libraries | Use here |
| --- | --- | --- | --- |
| `espressif/esp-sr` | 2.1.5, pinned (the version `esp_capture` 0.7.11 pins) | **Yes** | Echo cancellation in the board example; otherwise not linked |
| `espressif/esp_video` | 1.4.1 | No | Dependency, not used for audio |
| `espressif/esp_video_codec` | 0.5.7 | No | Dependency, not used for audio |
| `espressif/esp_image_effects` | 1.0.1 | Yes | Dependency, not linked for audio |
| `espressif/esp_new_jpeg` | 1.0.2 | Yes | Dependency, not linked for audio |

### Open licences

| Component | Version | License |
| --- | --- | --- |
| `livekit/livekit` (https://github.com/livekit/client-sdk-esp32) | 0.3.11, `fbf09edf27a504d82119f730a35bf00fa287f7c1` | Apache-2.0 |
| `livekit/nanopb` | 0.4.9~2 | Zlib |
| `livekit/khash` | 0.2.8 | MIT |
| `espressif/esp_websocket_client` (https://github.com/espressif/esp-protocols) | `70bf122fc8bc74622dcf7e15233b5b2af9088df5` | Apache-2.0 |
| `espressif/esp_libsrtp` | 1.0.0 | BSD (Cisco) |
| `espressif/cjson` | 1.7.19 | MIT |
| `espressif/dl_fft` | 0.8.0 | MIT |
| `espressif/esp-dsp` | 1.6.0 | Apache-2.0 |
| `espressif/esp_codec_dev` | 1.4.0 | Apache-2.0. ES8311 and ES7210 drivers for the board example |
| `espressif/cmake_utilities` | 0.5.3 | Apache-2.0 |
| `espressif/esp_lcd_ili9341` | 2.1.0 | Apache-2.0. Panel driver of the BOX-3 example, only in a build that shows the AI mark |
| `espressif/esp32-camera` | 2.2.0 | Apache-2.0 |
| `espressif/esp_cam_sensor` | 1.7.0 | Apache-2.0 |
| `espressif/esp_h264` | 1.5.1 | Apache-2.0. Not linked for audio; video codecs may carry patent terms of their own |
| `espressif/esp_jpeg` | 1.3.2 | Apache-2.0 |
| `espressif/esp_sccb_intf` | 1.0.0 | Apache-2.0 |
| `espressif/usb` | 1.5.0 | Apache-2.0 |
| `espressif/usb_host_uvc` | 2.4.2 | Apache-2.0 |

ESP-IDF 6.0.2 itself is provided by Espressif under Apache-2.0, and its Wi-Fi and PHY libraries are closed.
