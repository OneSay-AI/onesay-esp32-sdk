#!/usr/bin/env python3
"""Writes this example's NVS image from your filled copy of nvs.example.csv, with ESP-IDF's nvs_partition_gen.py.

Run it in a terminal where ESP-IDF's environment is active, so IDF_PATH is set:

    python make_nvs.py nvs.csv nvs.bin

Before ESP-IDF's generator runs, it refuses a CSV that still holds a placeholder value from nvs.example.csv, or a dev_secret that is
not an even number of hex digits. The image is written to a temporary file beside the output and renamed only when the generator
succeeds with a non-empty image. On any failure no output file is left, an earlier one included, so the flash command that follows
fails instead of writing an empty or old image. Standard library only.
"""
import csv
import os
import pathlib
import re
import subprocess
import sys
import tempfile

# The nvs partition's size in partitions.csv.
SIZE = "0x6000"
# Every value in nvs.example.csv that you must replace.
PLACEHOLDERS = frozenset({
    "YOUR_NETWORK", "YOUR_PASSWORD", "HEX_OF_THE_DEVICE_SECRET", "dev_YOUR_DEVICE", "prj_YOUR_PROJECT", "penv_YOUR_ENVIRONMENT",
    "app_YOUR_APPLICATION", "src_YOUR_MICROPHONE_SOURCE", "room_YOUR_ROOM", "appsess_YOUR_APP_SESSION",
    "dlg_YOUR_FIRST_CONNECTION_DELEGATION", "THE_KEY_THAT_DELEGATION_WAS_DECIDED_FOR",
})
HEX = re.compile(r"(?:[0-9A-Fa-f]{2})+")


def problems(rows):
    found = []
    for row in rows:
        if len(row) < 4 or row[1] != "data":
            continue
        key, encoding, value = row[0], row[2], row[3].strip()
        if value in PLACEHOLDERS:
            found.append(f"{key} still holds the placeholder {value}")
        elif encoding == "hex2bin" and not HEX.fullmatch(value):
            found.append(f"{key} is not an even number of hex digits")
    return found


def generator():
    override = os.environ.get("NVS_PARTITION_GEN")
    if override:
        return pathlib.Path(override)
    idf = os.environ.get("IDF_PATH")
    if not idf:
        sys.exit("IDF_PATH is not set: run this in a terminal where ESP-IDF's environment is active (. $IDF_PATH/export.sh)")
    return pathlib.Path(idf) / "components" / "nvs_flash" / "nvs_partition_generator" / "nvs_partition_gen.py"


def remove(path):
    try:
        path.unlink()
    except FileNotFoundError:
        pass


def main(argv):
    if len(argv) != 3:
        sys.exit("usage: python make_nvs.py nvs.csv nvs.bin")
    source, output = pathlib.Path(argv[1]), pathlib.Path(argv[2])
    remove(output)
    with source.open(newline="", encoding="utf-8") as handle:
        found = problems(csv.reader(handle))
    if found:
        sys.exit(f"{source}: replace every placeholder first; no image written:\n  " + "\n  ".join(found))
    tool = generator()
    if not tool.is_file():
        sys.exit(f"ESP-IDF's generator is not at {tool}; no image written")
    # ESP-IDF 6.0.2's generator writes only a name that ends in .bin, so the temporary name does too.
    descriptor, name = tempfile.mkstemp(prefix=output.name + ".", suffix=".tmp.bin", dir=output.resolve().parent)
    os.close(descriptor)
    temporary = pathlib.Path(name)
    try:
        result = subprocess.run([sys.executable, str(tool), "generate", str(source), str(temporary), SIZE])
        if result.returncode != 0:
            sys.exit(f"ESP-IDF's generator failed (exit {result.returncode}); no image written")
        if temporary.stat().st_size == 0:
            sys.exit("ESP-IDF's generator wrote an empty image; no image written")
        os.replace(temporary, output)
    finally:
        remove(temporary)
    print(f"{output} written ({output.stat().st_size} bytes)")


if __name__ == "__main__":
    main(sys.argv)
