# Security

## Reporting a vulnerability

Report it privately to `security@onesay.com`. Please do not open a public issue.

Include the SDK version, the board and ESP-IDF version, the steps to reproduce, and the impact. Do not send credentials, provisioning codes or Wi-Fi passwords. We acknowledge receipt within 3 working days.

## Supported versions

During the preview, security fixes go to the latest published version only.

| Version | Security fixes |
| --- | --- |
| Latest published version | Yes |
| Earlier versions | No |

## What this SDK assumes

- **The client is public.** Firmware, symbols, decompiled code, protocols and connection material can all be read and reproduced. Every authorization is checked on OneSay's servers, also for a client that bypasses this SDK.
- **No secret belongs in firmware.** Keep credentials in the device's protected storage, never in source code or logs.
- **Certificate checks stay on.** Validity dates and host names are always checked, so the device needs a trusted UTC time before it connects.

## Closed-source components

This SDK depends on Espressif components, fetched at build time. **The core of its RTC transport, `esp_peer`, contains a closed-source library,** including its ICE agent. So do `esp_audio_codec` and others listed in `THIRD_PARTY_NOTICES.md`.

We cannot audit that code, and a review of this repository does not cover it. `idf_component.yml` pins the direct dependencies and some transitive ones. The rest resolve through LiveKit's manifest; `examples/box3_agent_call` pins `esp-sr` at 2.1.5, the version `esp_capture` pins. `THIRD_PARTY_NOTICES.md` lists what we last built against. Keep your own `dependencies.lock`. We move these versions when Espressif publishes fixes. If you find a problem that you believe lies in one of them, report it to us as above; we will work with Espressif. You may also report it to Espressif directly.

## Your responsibilities

Your firmware's board code, storage protection, update path and physical security are yours. The board example is a reference, not a hardened product.
