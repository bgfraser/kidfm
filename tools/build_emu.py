#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2027 bgfraser (kidfm)
"""Compile kidfm for the site's PLAY page: firmware/host/emu.c (the firmware's UI, sequencer and sound on the
test harness) to WebAssembly, with Emscripten.

  python3 tools/build_emu.py [VERSION]            -> build/emu/kidfm-emu.wasm

  python3 tools/build_emu.py --headers            -> build/gen/*.h only (what ./build.sh also makes)

VERSION (digits and dots, as 1.3.0) is what the start screen and the grown-up menu show; without it, DEV.
No JieLi toolchain, SDK or FM-1 is needed. The generated headers (fonts, icons, tables, samples) need Python with
Pillow and are made when they are missing; the compiling needs emcc. Without emcc on the PATH, Emscripten's
container does the compiling, and as it has no Pillow the headers are made outside it first:

  python3 tools/build_emu.py --headers            # (not needed after ./build.sh)
  docker run --rm -v "$PWD":/src -w /src emscripten/emsdk:4.0.10 python3 tools/build_emu.py 1.3.0
"""
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
GEN = ROOT / "build" / "gen"
OUT = ROOT / "build" / "emu"
HEADERS = [("gen_font.py", "felucca_font.h"), ("gen_icons.py", "felucca_icons.h"), ("gen_tables.py", "felucca_tables.h"),
           ("gen_samples.py", "felucca_samples.h"), ("gen_drumkits.py", "felucca_drumkits.h"),
           ("gen_fm6_patches.py", "felucca_fm6.h"), ("gen_logo.py", "sloop_logo.h")]
EXPORTS = ["init", "rate", "frames", "screen", "passes_run", "button", "key", "turn", "release_all", "leds", "block"]


def headers():
    """the generated headers, as tools/build.py makes them; made only when missing"""
    GEN.mkdir(parents=True, exist_ok=True)
    for script, header in HEADERS:
        if not (GEN / header).exists():
            subprocess.run([sys.executable, str(ROOT / "tools" / script), str(GEN / header)], cwd=ROOT, check=True)


def main(argv):
    if argv[1:] == ["--headers"]:
        headers()
        print(f"headers: {GEN}")
        return
    version = argv[1] if len(argv) > 1 else ""
    if version and not re.fullmatch(r"[0-9]+(\.[0-9]+)+", version):
        sys.exit(f"version {version!r}: digits and dots")
    if not shutil.which("emcc"):
        sys.exit("emcc is not on the PATH: install Emscripten, or run this in its container (see the top of this file)")
    headers()
    OUT.mkdir(parents=True, exist_ok=True)
    wasm = OUT / "kidfm-emu.wasm"
    subprocess.run(["emcc", str(ROOT / "firmware" / "host" / "emu.c"), "-O2", "-fwrapv", "-fno-strict-aliasing", "-w",
                    "-DFELUCCA_VERSION=\"KIDFM " + (version or "DEV") + "\"",
                    "-I" + str(GEN), "-I" + str(ROOT / "firmware" / "src"), "-I" + str(ROOT / "firmware" / "hal"),
                    "--no-entry", "-sSTANDALONE_WASM=1", "-sFILESYSTEM=0", "-sALLOW_MEMORY_GROWTH=0",
                    "-sINITIAL_MEMORY=67108864", "-sSTACK_SIZE=1048576",
                    "-sEXPORTED_FUNCTIONS=" + ",".join("_emu_" + n for n in EXPORTS),
                    "-o", str(wasm)], cwd=ROOT, check=True)
    print(f"emulator: {wasm} ({wasm.stat().st_size} B)")


if __name__ == "__main__":
    main(sys.argv)
