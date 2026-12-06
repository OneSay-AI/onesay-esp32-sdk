# LiveKit ESP32 signaling reassembly patch

This directory patches the LiveKit ESP32 client SDK
([livekit/client-sdk-esp32](https://github.com/livekit/client-sdk-esp32),
v0.3.11) at build time. It is used only when `CONFIG_ONESAY_RTC_ENABLED` is set;
Task-only builds do not use it.

What the patched behaviour is: a signaling message that arrives in several
WebSocket data events is put together before it is decoded. Upstream decodes
every event by itself, so a join response that arrived in two parts was lost and
the join failed. The change is upstream pull request 144
(https://github.com/livekit/client-sdk-esp32/pull/144, open, head `b3b2f83398`). The
file `core/signaling.c` is the pull request's, byte for byte; its Kconfig option
`LK_SIGNAL_MAX_MESSAGE_SIZE` (262144) is a compile definition of that one component
instead, so one file is replaced. A message over the bound is dropped. No public header,
structure layout, Kconfig option or wire field changes.

`prepare.py` checks the exact upstream source files and the patch hash in
`source-lock.json`, and writes the patched `core/signaling.c` into the build
directory only; the managed component files stay unchanged. `overlay.cmake`
replaces that one source file in the build. It is deleted with the first pinned
upstream release that carries the pull request.

The upstream LiveKit ESP32 client SDK is licensed under the Apache License,
Version 2.0. `signal-reassembly.patch` and the file generated from it are
modifications of that work and are distributed under the same licence; see
`THIRD_PARTY_NOTICES.md` in the component root.
