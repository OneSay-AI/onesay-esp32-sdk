"""Generate the LiveKit Room creation and media-task teardown cleanup sources in the build tree.

No download, dependency edit, managed-source write, patch parser, or vendored tree.
No public header, structure layout, or protobuf file is modified.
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


# Exact bounded lifecycle replacements; these are not a general patch engine.
TEARDOWN_REPLACEMENTS = {
    "core/engine.c": [
        [
            "#include <stdlib.h>",
            "#include <stdlib.h>\n#include <stdatomic.h>"
        ],
        [
            "/// forcibly deleting it.",
            "/// returning failure with ownership retained."
        ],
        [
            "    bool is_media_streaming;",
            "    atomic_bool is_media_streaming;\n    SemaphoreHandle_t media_done_sem;\n    bool media_task_pending;\n    bool capture_started;"
        ],
        [
            "    bool is_running;",
            "    atomic_bool is_running;"
        ],
        [
            "    media_lib_thread_destroy(NULL);",
            "    // No engine or media owner access is permitted after completion is signaled.\n    xSemaphoreGive(eng->media_done_sem);\n    media_lib_thread_destroy(NULL);"
        ],
        [
            "static engine_err_t media_stream_begin(engine_t *eng)\n{",
            "static engine_err_t media_stream_end(engine_t *eng);\n\nstatic engine_err_t media_stream_begin(engine_t *eng)\n{\n    if (eng->media_task_pending || eng->capture_started) {\n        return ENGINE_ERR_MEDIA;\n    }\n    if (eng->media_done_sem == NULL) {\n        eng->media_done_sem = xSemaphoreCreateBinary();\n        if (eng->media_done_sem == NULL) return ENGINE_ERR_NO_MEM;\n    }\n    eng->capture_started = true;"
        ],
        [
            "        ESP_LOGE(TAG, \"Failed to start capture\");\n        return ENGINE_ERR_MEDIA;",
            "        ESP_LOGE(TAG, \"Failed to start capture\");\n        media_stream_end(eng);\n        return ENGINE_ERR_MEDIA;"
        ],
        [
            "    eng->is_media_streaming = true;",
            "    eng->is_media_streaming = true;\n    eng->media_task_pending = true;"
        ],
        [
            "        eng->is_media_streaming = false;\n        return ENGINE_ERR_MEDIA;",
            "        eng->media_task_pending = false;\n        media_stream_end(eng);\n        return ENGINE_ERR_MEDIA;"
        ],
        [
            "    if (!eng->is_media_streaming) {\n        return ENGINE_ERR_NONE;\n    }\n    eng->is_media_streaming = false;\n    esp_capture_stop(eng->options.media.capturer);",
            "    eng->is_media_streaming = false;\n    if (eng->capture_started) {\n        int stopped = esp_capture_stop(eng->options.media.capturer);\n        if (stopped != ESP_CAPTURE_ERR_OK && stopped != ESP_CAPTURE_ERR_INVALID_STATE) {\n            return ENGINE_ERR_MEDIA;\n        }\n        eng->capture_started = false;\n    }\n    if (eng->media_task_pending) {\n        if (xSemaphoreTake(eng->media_done_sem, pdMS_TO_TICKS(ENGINE_TASK_JOIN_TIMEOUT_MS)) != pdTRUE) {\n            ESP_LOGW(TAG, \"Media task did not exit in time; retaining owners\");\n            return ENGINE_ERR_MEDIA;\n        }\n        eng->media_task_pending = false;\n    }"
        ],
        [
            "static void cleanup_previous_connection(engine_t *eng)\n{\n    media_stream_end(eng);",
            "static bool cleanup_previous_connection(engine_t *eng)\n{\n    if (media_stream_end(eng) != ENGINE_ERR_NONE) {\n        eng->failure_reason = LIVEKIT_FAILURE_REASON_MEDIA_FAILURE;\n        return false;\n    }"
        ],
        [
            "    memset(&eng->session, 0, sizeof(eng->session));\n}",
            "    memset(&eng->session, 0, sizeof(eng->session));\n    return true;\n}"
        ],
        [
            "        case EV_CMD_CONNECT:\n            SAFE_FREE(eng->server_url);",
            "        case EV_CMD_CONNECT:\n            if ((eng->media_task_pending || eng->capture_started) && !cleanup_previous_connection(eng)) break;\n            SAFE_FREE(eng->server_url);"
        ],
        [
            "            media_stream_begin(eng);",
            "            if (media_stream_begin(eng) != ENGINE_ERR_NONE) {\n                eng->failure_reason = LIVEKIT_FAILURE_REASON_MEDIA_FAILURE;\n                event_enqueue(eng, &(engine_event_t){ .type = EV_CMD_CLOSE }, true);\n            }"
        ],
        [
            "            cleanup_previous_connection(eng);\n\n            eng->retry_count++;",
            "            if (!cleanup_previous_connection(eng)) {\n                event_enqueue(eng, &(engine_event_t){ .type = EV_MAX_RETRIES_REACHED }, true);\n                break;\n            }\n\n            eng->retry_count++;"
        ],
        [
            "        case EV_TIMER_EXP:\n            eng->state = ENGINE_STATE_CONNECTING;",
            "        case EV_TIMER_EXP:\n            if (eng->media_task_pending || eng->capture_started) break;\n            eng->state = ENGINE_STATE_CONNECTING;"
        ],
        [
            "    if (xTaskCreate(\n        engine_task,\n        \"engine_task\",\n        CONFIG_LK_ENGINE_TASK_STACK_SIZE,\n        (void *)eng,\n        5,\n        &eng->task_handle\n    ) != pdPASS) {\n        goto _init_failed;\n    }\n\n",
            ""
        ],
        [
            "    return eng;",
            "    // Start callbacks only after initialization can no longer fail.\n    if (xTaskCreate(\n        engine_task,\n        \"engine_task\",\n        CONFIG_LK_ENGINE_TASK_STACK_SIZE,\n        (void *)eng,\n        5,\n        &eng->task_handle\n    ) != pdPASS) {\n        goto _init_failed;\n    }\n    return eng;"
        ],
        [
            "        // and crash. Only force deletion if the task fails to exit in time.",
            "        // and crash. Retain the engine if completion cannot be established."
        ],
        [
            "            ESP_LOGW(TAG, \"Engine task did not exit in time; forcing deletion\");\n            vTaskDelete(eng->task_handle);",
            "            ESP_LOGW(TAG, \"Engine task did not exit in time; retaining owners\");\n            return ENGINE_ERR_OTHER;"
        ],
        [
            "    media_stream_end(eng);\n\n    if (eng->signal_handle",
            "    if (media_stream_end(eng) != ENGINE_ERR_NONE) return ENGINE_ERR_MEDIA;\n    if (eng->media_done_sem != NULL) {\n        vSemaphoreDelete(eng->media_done_sem);\n        eng->media_done_sem = NULL;\n    }\n\n    if (eng->signal_handle"
        ]
    ],
    "core/livekit.c": [
        [
            "    free(room);\n    return ret;",
            "    // Join the engine before releasing its callback context and managers.\n    if (room->engine != NULL) {\n        if (engine_destroy(room->engine) != ENGINE_ERR_NONE) {\n            *handle = (livekit_room_handle_t)room;\n            return LIVEKIT_ERR_ENGINE;\n        }\n    }\n    if (room->rpc_manager != NULL) {\n        rpc_manager_destroy(room->rpc_manager);\n    }\n    if (room->data_stream_reader != NULL) {\n        data_stream_reader_destroy(room->data_stream_reader);\n    }\n    if (room->data_stream_writer != NULL) {\n        data_stream_writer_destroy(room->data_stream_writer);\n    }\n    free(room);\n    return ret;"
        ],
        [
            "    engine_destroy(room->engine);\n    rpc_manager_destroy(room->rpc_manager);\n    data_stream_reader_destroy(room->data_stream_reader);\n    data_stream_writer_destroy(room->data_stream_writer);",
            "    if (engine_destroy(room->engine) != ENGINE_ERR_NONE) return LIVEKIT_ERR_ENGINE;\n    if (room->rpc_manager != NULL) rpc_manager_destroy(room->rpc_manager);\n    if (room->data_stream_reader != NULL) data_stream_reader_destroy(room->data_stream_reader);\n    if (room->data_stream_writer != NULL) data_stream_writer_destroy(room->data_stream_writer);"
        ]
    ],
}


def apply_teardown(relative, text):
    for old, new in TEARDOWN_REPLACEMENTS.get(relative, []):
        require(text.count(old) == 1, "Lifecycle seam moved: " + relative)
        text = text.replace(old, new)
    return text


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--component-dir", required=True)
    parser.add_argument("--build-dir", required=True)
    args = parser.parse_args()
    component = Path(args.component_dir).resolve(strict=True)
    build = Path(args.build_dir).resolve(strict=True)
    output = build / "onesay-livekit-audio-name"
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
    require(digest((here / "audio-track-name.patch").read_bytes()) == lock["patch_sha256"],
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
    generated = {}
    for relative in ("core/livekit.c", "core/engine.c"):
        text = originals[relative].decode("utf-8")
        data = apply_teardown(relative, text).encode("utf-8")
        require(digest(data) == lock["outputs"][relative], "Output differs from the patch: " + relative)
        generated[relative] = data
    # Idempotent configure: same bytes are reused; another patch version requires
    # the existing owned build-clean workflow, never a source-tree rewrite.
    for relative, data in generated.items():
        destination = output / relative
        require(not destination.is_symlink(), "Refuse generated file symlink")
        require(output in destination.resolve().parents, "Generated output escaped build directory")
        require(not destination.exists() or destination.read_bytes() == data,
                "Existing output differs; clean this owned build directory first")
    for relative, data in generated.items():
        destination = output / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        if not destination.exists():
            destination.write_bytes(data)
    receipt = {
        "status": "SOURCE_GENERATED",
        "upstream_commit": lock["upstream_commit"],
        "source_lock_sha256": digest(lock_bytes),
        "patch_sha256": lock["patch_sha256"],
        "component_directory": str(component), "output_directory": str(output),
        "inputs": lock["inputs"], "outputs": lock["outputs"],
        "managed_source_modified": False, "source_files_replaced_in_target": 2,
    }
    for row in lock["inputs"]:
        require(digest((component / row["path"]).read_bytes()) == row["sha256"],
                "Managed input changed during generation: " + row["path"])
    receipt_path = output / "source-receipt.json"
    require(not receipt_path.is_symlink(), "Refuse receipt symlink")
    receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
