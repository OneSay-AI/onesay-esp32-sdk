#!/usr/bin/env python3
"""Fetches tempotian/codec_board 1.0.2 from the ESP Component Registry into components/codec_board and applies this example's ESP-IDF 6 patch.

Its licence text is the Espressif Modified MIT licence, for use with Espressif products only, so this repository does not carry it. The archive
is checked by exact hash, and after the patch every file is compared with codec_board.sha256. Standard library and the patch tool only.
"""
import hashlib
import io
import os
import pathlib
import shutil
import subprocess
import sys
import urllib.request
import zipfile

URL = "https://components-file.espressif.com/components/tempotian/codec_board/1.0.2/tempotian__codec_board-v1.0.2.zip"
ZIP_SHA256 = "26cbd1502c3112e29c326b26b847083aa8dc4a9b3d82021608b8ec9b52b1fc01"
HERE = pathlib.Path(__file__).resolve().parent
TARGET = HERE / "components" / "codec_board"


def main():
    if TARGET.exists():
        shutil.rmtree(TARGET)
    TARGET.mkdir(parents=True)
    source = os.environ.get("CODEC_BOARD_ZIP")
    archive = pathlib.Path(source).read_bytes() if source else urllib.request.urlopen(URL, timeout=60).read()
    if hashlib.sha256(archive).hexdigest() != ZIP_SHA256:
        shutil.rmtree(TARGET)
        sys.exit("codec_board's archive does not have the expected hash")
    zipfile.ZipFile(io.BytesIO(archive)).extractall(TARGET)
    subprocess.run(["patch", "-s", "-p1", "-d", str(TARGET), "-i", str(HERE / "codec_board-idf6.patch")], check=True)
    wrong = []
    for line in (HERE / "codec_board.sha256").read_text().splitlines():
        digest, name = line.split("  ", 1)
        path = TARGET / name
        if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            wrong.append(name)
    if wrong:
        shutil.rmtree(TARGET)
        sys.exit("codec_board differs from the expected bytes: " + ", ".join(wrong))
    # codec_board 1.0.2 asks for esp_codec_dev ~1.5; LiveKit's av_render needs ~1.4. The solver cannot meet both, and 1.4 is what ran.
    manifest = TARGET / "idf_component.yml"
    manifest.write_text(manifest.read_text().replace("espressif/esp_codec_dev: ~1.5", "espressif/esp_codec_dev: ~1.4"))
    print("codec_board 1.0.2 ready in components/codec_board")


if __name__ == "__main__":
    main()
