"""Generate the LiveKit RPC reply-destination source in the build tree.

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
# not a general patch engine. rpc-reply-destination.patch is the applied form.
REPLACEMENTS = [
    (
        "    khash_t(handlers) *handlers;\n} rpc_manager_t;\n",
        "    khash_t(handlers) *handlers;\n} rpc_manager_t;\n"
        "\n"
        "/// Borrowed state of one synchronous handler call. A result must be sent before\n"
        "/// the handler returns; every reply is addressed only to the original caller.\n"
        "typedef struct {\n"
        "    rpc_manager_t *manager;\n"
        "    const char *request_id;\n"
        "    const char *caller_identity;\n"
        "} rpc_invocation_ctx_t;\n"
        "\n"
        "static bool send_to_caller(rpc_manager_t *manager, livekit_pb_data_packet_t *packet, const char *caller_identity)\n"
        "{\n"
        "    char *destination[1] = { (char *)caller_identity };\n"
        "    packet->destination_identities_count = 1;\n"
        "    packet->destination_identities = destination;\n"
        "    bool sent = manager->options.send_packet(packet, manager->options.ctx);\n"
        "    packet->destination_identities_count = 0;\n"
        "    packet->destination_identities = NULL;\n"
        "    return sent;\n"
        "}\n",
        1,
    ),
    (
        "    rpc_manager_t *manager = (rpc_manager_t *)ctx;\n    if (result->payload",
        "    const rpc_invocation_ctx_t *call = (const rpc_invocation_ctx_t *)ctx;\n"
        "    rpc_manager_t *manager = call->manager;\n"
        "    const char *caller_identity = call->caller_identity;\n"
        "    if (result->id == NULL || strcmp(result->id, call->request_id) != 0) {\n"
        "        ESP_LOGE(TAG, \"Result does not match the invocation\");\n"
        "        return false;\n"
        "    }\n"
        "    if (result->payload",
        1,
    ),
    (
        "manager->options.send_packet(&res_packet, manager->options.ctx)",
        "send_to_caller(manager, &res_packet, caller_identity)",
        3,
    ),
    (
        "manager->options.send_packet(&ack_packet, manager->options.ctx)",
        "send_to_caller(manager, &ack_packet, caller_identity)",
        1,
    ),
    (
        "    livekit_rpc_invocation_t invocation = {\n",
        "    rpc_invocation_ctx_t invocation_ctx = {\n"
        "        .manager = manager,\n"
        "        .request_id = request->id,\n"
        "        .caller_identity = caller_identity\n"
        "    };\n"
        "    livekit_rpc_invocation_t invocation = {\n",
        1,
    ),
    (
        "        .ctx = manager\n    };",
        "        .ctx = &invocation_ctx\n    };",
        1,
    ),
]


def apply(text):
    for old, new, count in REPLACEMENTS:
        require(text.count(old) == count, "RPC reply seam moved")
        text = text.replace(old, new)
    return text


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--component-dir", required=True)
    parser.add_argument("--build-dir", required=True)
    args = parser.parse_args()
    component = Path(args.component_dir).resolve(strict=True)
    build = Path(args.build_dir).resolve(strict=True)
    output = build / "onesay-livekit-rpc-reply-target"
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
    require(digest((here / "rpc-reply-destination.patch").read_bytes()) == lock["patch_sha256"],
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
    relative = "core/rpc_manager.c"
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
