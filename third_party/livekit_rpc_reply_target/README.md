# LiveKit ESP32 RPC reply destination patch

This directory patches the LiveKit ESP32 client SDK
([livekit/client-sdk-esp32](https://github.com/livekit/client-sdk-esp32),
v0.3.11) at build time. It is used only when `CONFIG_ONESAY_RTC_ENABLED` is set;
Task-only builds do not use it.

What the patched behaviour is: RPC replies go only to the caller. Every RPC
acknowledgement, handler result and unsupported-method or unsupported-version
result is addressed to the participant that sent the request, instead of being
sent without a destination. A result whose request ID is missing or does not
match is rejected. No public header, structure layout, Kconfig option or wire
field changes. `send_result` must be called before the handler returns.

`prepare.py` checks the exact upstream source files and the patch hash in
`source-lock.json`, and writes the patched `core/rpc_manager.c` into the build
directory only; the managed component files stay unchanged. `overlay.cmake`
replaces that one source file in the build.

The upstream LiveKit ESP32 client SDK is licensed under the Apache License,
Version 2.0. `rpc-reply-destination.patch` and the file generated from it are
modifications of that work and are distributed under the same licence; see
`THIRD_PARTY_NOTICES.md` in the component root.
