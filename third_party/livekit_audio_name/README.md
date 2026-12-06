# LiveKit ESP32 lifecycle cleanup patch

This directory patches the LiveKit ESP32 client SDK
([livekit/client-sdk-esp32](https://github.com/livekit/client-sdk-esp32),
v0.3.11) at build time. It is used only when `CONFIG_ONESAY_RTC_ENABLED` is set;
Task-only builds do not use it.

What the patched behaviour is:

- A failed Room creation releases everything it created.
- Stopping media waits for the media task to finish before its resources are
  released, within the SDK's existing five-second bound; a failed stop or destroy
  reports the failure and keeps the resources for a retry.

No public header, structure layout, Kconfig option, protobuf definition or wire
field changes; the SDK publishes the audio track under upstream's default name
(`CONFIG_LK_PUB_AUDIO_TRACK_NAME`) and source `MICROPHONE`. `prepare.py` checks
the exact upstream source files and writes the patched `core/livekit.c` and
`core/engine.c` into the build directory only; the managed component files stay
unchanged. `overlay.cmake` replaces those two translation units in the build.

The upstream LiveKit ESP32 client SDK is licensed under the Apache License,
Version 2.0. `audio-track-name.patch` and the files generated from it are
modifications of that work and are distributed under the same licence; see
`THIRD_PARTY_NOTICES.md` in the component root.
