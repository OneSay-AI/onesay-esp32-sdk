"""Generate the LiveKit signaling reassembly source in the build tree.

No download, dependency edit, managed-source write, patch parser, or vendored tree.
"""
import argparse
import hashlib
import json
from pathlib import Path


def digest(data):
    return hashlib.sha256(data).hexdigest()


def require(condition, message):
    if not condition:
        raise SystemExit(message)


# Exact bounded replacements with their exact expected occurrence counts; this is
# not a general patch engine. signal-reassembly.patch is the applied form.
REPLACEMENTS = [
    (
        " */\n"
        "\n"
        "#include \"freertos/FreeRTOS.h\"\n"
        "#include \"freertos/timers.h\"\n",
        " */\n"
        "\n"
        "#include <string.h>\n"
        "#include \"freertos/FreeRTOS.h\"\n"
        "#include \"freertos/timers.h\"\n",
        1,
    ),
    (
        "#include \"esp_websocket_client.h\"\n"
        "#include \"esp_tls.h\"\n"
        "\n"
        "#include \"protocol.h\"\n",
        "#include \"esp_websocket_client.h\"\n"
        "#include \"esp_tls.h\"\n"
        "#include \"esp_heap_caps.h\"\n"
        "\n"
        "#include \"protocol.h\"\n",
        1,
    ),
    (
        "#define SIGNAL_WS_CLOSE_CODE           1000\n"
        "#define SIGNAL_WS_CLOSE_TIMEOUT_MS     250\n"
        "\n"
        "typedef struct {\n",
        "#define SIGNAL_WS_CLOSE_CODE           1000\n"
        "#define SIGNAL_WS_CLOSE_TIMEOUT_MS     250\n"
        "#define SIGNAL_MAX_MESSAGE_SIZE        CONFIG_LK_SIGNAL_MAX_MESSAGE_SIZE\n"
        "\n"
        "/// State for reassembling a signaling message delivered across multiple\n"
        "/// WebSocket data events. The WebSocket client posts any frame larger than its\n"
        "/// receive buffer as a sequence of fragments over the same buffer, so a message\n"
        "/// that exceeds `SIGNAL_WS_BUFFER_SIZE` arrives in pieces that must be\n"
        "/// reassembled before decoding.\n"
        "typedef struct {\n"
        "    uint8_t *buf;     /// Reassembly buffer, sized to the full message, or NULL when idle.\n"
        "    size_t total;     /// Expected total message size (`payload_len` of the frame).\n"
        "    size_t received;  /// Bytes copied into `buf` so far.\n"
        "    bool overflow;    /// True once a message was rejected; its remaining fragments are skipped.\n"
        "} signal_reassembly_t;\n"
        "\n"
        "typedef struct {\n",
        1,
    ),
    (
        "    TimerHandle_t ping_timeout_timer;\n"
        "    int64_t rtt;\n"
        "\n"
        "#if CONFIG_LK_BENCHMARK\n",
        "    TimerHandle_t ping_timeout_timer;\n"
        "    int64_t rtt;\n"
        "    signal_reassembly_t reassembly;\n"
        "\n"
        "#if CONFIG_LK_BENCHMARK\n",
        1,
    ),
    (
        "}\n"
        "\n"
        "static void on_ws_event(void *ctx, esp_event_base_t base, int32_t event_id, void *event_data)\n"
        "{\n",
        "}\n"
        "\n"
        "/// Decodes a complete signaling message and dispatches it to the receiver.\n"
        "static void handle_message(signal_t *sg, const uint8_t *buf, size_t len)\n"
        "{\n"
        "    livekit_pb_signal_response_t res = {};\n"
        "    if (!protocol_signal_response_decode(buf, len, &res)) {\n"
        "        return;\n"
        "    }\n"
        "    if (res.which_message == 0) {\n"
        "        // Response type is not supported yet.\n"
        "        protocol_signal_response_free(&res);\n"
        "        return;\n"
        "    }\n"
        "    if (!res_middleware(sg, &res)) {\n"
        "        // Don't forward.\n"
        "        protocol_signal_response_free(&res);\n"
        "        return;\n"
        "    }\n"
        "    if (!sg->options.on_res(&res, sg->options.ctx)) {\n"
        "        // Ownership was not taken.\n"
        "        protocol_signal_response_free(&res);\n"
        "    }\n"
        "}\n"
        "\n"
        "/// Releases any in-progress reassembly state.\n"
        "static void reassembly_reset(signal_t *sg)\n"
        "{\n"
        "    SAFE_FREE(sg->reassembly.buf);\n"
        "    sg->reassembly.total = 0;\n"
        "    sg->reassembly.received = 0;\n"
        "    sg->reassembly.overflow = false;\n"
        "}\n"
        "\n"
        "/// Handles a single WebSocket data event, reassembling fragmented messages.\n"
        "///\n"
        "/// The WebSocket client delivers a frame larger than its receive buffer as\n"
        "/// multiple events: the first carries `payload_offset == 0`, each subsequent\n"
        "/// event advances `payload_offset`, and all events report the full frame length\n"
        "/// in `payload_len`. A message that fits in a single event is decoded in place\n"
        "/// without allocating.\n"
        "///\n"
        "static void handle_data(signal_t *sg, const esp_websocket_event_data_t *data)\n"
        "{\n"
        "    if (data->data_len < 1) {\n"
        "        return;\n"
        "    }\n"
        "    size_t total = data->payload_len > 0 ? (size_t)data->payload_len : (size_t)data->data_len;\n"
        "    size_t offset = data->payload_offset >= 0 ? (size_t)data->payload_offset : 0;\n"
        "\n"
        "    // Fast path: the whole message arrived in one event.\n"
        "    if (offset == 0 && (size_t)data->data_len == total) {\n"
        "        handle_message(sg, (const uint8_t *)data->data_ptr, (size_t)data->data_len);\n"
        "        return;\n"
        "    }\n"
        "\n"
        "    // First fragment: begin reassembly. A new frame always restarts at offset 0,\n"
        "    // so discard any partial state left over from an interrupted message.\n"
        "    if (offset == 0) {\n"
        "        reassembly_reset(sg);\n"
        "        if (total > SIGNAL_MAX_MESSAGE_SIZE) {\n"
        "            ESP_LOGE(TAG, \"Dropping oversized signaling message: %zu bytes (max %d)\",\n"
        "                total, SIGNAL_MAX_MESSAGE_SIZE);\n"
        "            sg->reassembly.overflow = true;\n"
        "            return;\n"
        "        }\n"
        "        uint8_t *buf = heap_caps_malloc(total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);\n"
        "        if (buf == NULL) {\n"
        "            buf = malloc(total);\n"
        "        }\n"
        "        if (buf == NULL) {\n"
        "            ESP_LOGE(TAG, \"Failed to allocate %zu bytes for signaling message\", total);\n"
        "            sg->reassembly.overflow = true;\n"
        "            return;\n"
        "        }\n"
        "        sg->reassembly.buf = buf;\n"
        "        sg->reassembly.total = total;\n"
        "        sg->reassembly.received = 0;\n"
        "    }\n"
        "\n"
        "    // Continuation fragment for a message we already decided to drop.\n"
        "    if (sg->reassembly.overflow) {\n"
        "        return;\n"
        "    }\n"
        "    // Continuation fragment with no active reassembly, or inconsistent framing.\n"
        "    if (sg->reassembly.buf == NULL ||\n"
        "        total != sg->reassembly.total ||\n"
        "        offset != sg->reassembly.received ||\n"
        "        offset + (size_t)data->data_len > sg->reassembly.total) {\n"
        "        ESP_LOGW(TAG, \"Discarding malformed signaling fragment\");\n"
        "        reassembly_reset(sg);\n"
        "        return;\n"
        "    }\n"
        "\n"
        "    memcpy(sg->reassembly.buf + offset, data->data_ptr, (size_t)data->data_len);\n"
        "    sg->reassembly.received += (size_t)data->data_len;\n"
        "\n"
        "    if (sg->reassembly.received == sg->reassembly.total) {\n"
        "        handle_message(sg, sg->reassembly.buf, sg->reassembly.received);\n"
        "        reassembly_reset(sg);\n"
        "    }\n"
        "}\n"
        "\n"
        "static void on_ws_event(void *ctx, esp_event_base_t base, int32_t event_id, void *event_data)\n"
        "{\n",
        1,
    ),
    (
        "        case WEBSOCKET_EVENT_DISCONNECTED:\n"
        "        case WEBSOCKET_EVENT_FINISH:\n"
        "            if (sg->is_terminal_state) {\n"
        "                break;\n",
        "        case WEBSOCKET_EVENT_DISCONNECTED:\n"
        "        case WEBSOCKET_EVENT_FINISH:\n"
        "            // Drop any partially reassembled message from the dead connection.\n"
        "            reassembly_reset(sg);\n"
        "            if (sg->is_terminal_state) {\n"
        "                break;\n",
        1,
    ),
    (
        "            break;\n"
        "        case WEBSOCKET_EVENT_DATA:\n"
        "            if (data->op_code != WS_TRANSPORT_OPCODES_BINARY) {\n"
        "                break;\n"
        "            }\n"
        "            if (data->data_len < 1) break;\n"
        "            livekit_pb_signal_response_t res = {};\n"
        "            if (!protocol_signal_response_decode((const uint8_t *)data->data_ptr, (size_t)data->data_len, &res)) {\n"
        "                break;\n"
        "            }\n"
        "            if (res.which_message == 0) {\n"
        "                // Response type is not supported yet.\n"
        "                protocol_signal_response_free(&res);\n"
        "                break;\n"
        "            }\n"
        "            if (!res_middleware(sg, &res)) {\n"
        "                // Don't forward.\n"
        "                protocol_signal_response_free(&res);\n"
        "                break;\n"
        "            }\n"
        "            if (!sg->options.on_res(&res, sg->options.ctx)) {\n"
        "                // Ownership was not taken.\n"
        "                protocol_signal_response_free(&res);\n"
        "            }\n"
        "            break;\n"
        "        default:\n",
        "            break;\n"
        "        case WEBSOCKET_EVENT_DATA:\n"
        "            // Only binary frames carry signaling messages. The opcode is checked\n"
        "            // on the first fragment; continuation fragments of the same frame may\n"
        "            // report a continuation opcode and are matched by offset.\n"
        "            if (data->payload_offset == 0 &&\n"
        "                data->op_code != WS_TRANSPORT_OPCODES_BINARY) {\n"
        "                break;\n"
        "            }\n"
        "            handle_data(sg, data);\n"
        "            break;\n"
        "        default:\n",
        1,
    ),
    (
        "        esp_websocket_client_destroy(sg->ws);\n"
        "    }\n"
        "    free(sg);\n"
        "    return SIGNAL_ERR_NONE;\n",
        "        esp_websocket_client_destroy(sg->ws);\n"
        "    }\n"
        "    reassembly_reset(sg);\n"
        "    free(sg);\n"
        "    return SIGNAL_ERR_NONE;\n",
        1,
    ),
]


def apply(text):
    for old, new, count in REPLACEMENTS:
        require(text.count(old) == count, "Signaling reassembly seam moved")
        text = text.replace(old, new)
    return text


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--component-dir", required=True)
    parser.add_argument("--build-dir", required=True)
    args = parser.parse_args()
    component = Path(args.component_dir).resolve(strict=True)
    build = Path(args.build_dir).resolve(strict=True)
    output = build / "onesay-livekit-signal-reassembly"
    require(component != build and component not in build.parents,
            "Build output must not be inside the managed component")
    require(not output.is_symlink(), "Refuse symlink overlay output")
    require(output != component and output not in component.parents,
            "Generated output must not contain managed source")
    here = Path(__file__).resolve().parent
    lock_bytes = (here / "source-lock.json").read_bytes()
    lock = json.loads(lock_bytes)
    require(lock["upstream_commit"] == "fbf09edf27a504d82119f730a35bf00fa287f7c1",
            "Unexpected upstream source")
    require(digest((here / "signal-reassembly.patch").read_bytes()) == lock["patch_sha256"],
            "Patch hash mismatch")
    # Verify every selected source before writing any generated output.
    originals = {}
    for row in lock["inputs"]:
        relative = Path(row["path"])
        require(not relative.is_absolute() and ".." not in relative.parts,
                "Invalid locked path")
        original = component / relative
        resolved = original.resolve(strict=True)
        require(component in resolved.parents and not original.is_symlink(),
                "Source escapes component")
        data = original.read_bytes()
        require(digest(data) == row["sha256"], "LiveKit source hash mismatch: " + row["path"])
        originals[row["path"]] = data
    relative = "core/signaling.c"
    data = apply(originals[relative].decode("utf-8")).encode("utf-8")
    require(digest(data) == lock["outputs"][relative], "Output differs from the patch: " + relative)
    require(set(lock["outputs"]) == {relative}, "Unexpected generated output")
    # Idempotent configure: same bytes are reused; another patch version requires
    # the existing owned build-clean workflow, never a source-tree rewrite.
    destination = output / relative
    require(not destination.is_symlink(), "Refuse generated file symlink")
    require(output in destination.resolve().parents, "Generated output escaped build directory")
    require(not destination.exists() or destination.read_bytes() == data,
            "Existing output differs; clean this owned build directory first")
    destination.parent.mkdir(parents=True, exist_ok=True)
    if not destination.exists():
        destination.write_bytes(data)
    receipt = {
        "status": "SOURCE_GENERATED_ONLY",
        "upstream_commit": lock["upstream_commit"],
        "source_lock_sha256": digest(lock_bytes),
        "patch_sha256": lock["patch_sha256"],
        "component_directory": str(component), "output_directory": str(output),
        "inputs": lock["inputs"], "outputs": lock["outputs"],
        "managed_source_modified": False, "source_files_replaced_in_target": 1,
    }
    for row in lock["inputs"]:
        require(digest((component / row["path"]).read_bytes()) == row["sha256"],
                "Managed input changed during generation: " + row["path"])
    receipt_path = output / "source-receipt.json"
    require(not receipt_path.is_symlink(), "Refuse receipt symlink")
    receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
