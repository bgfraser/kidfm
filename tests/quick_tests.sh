#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# (kidfm) The quick checks a pull request gets (.github/workflows/ci.yml), a minute or so: the kid mode's simulator,
# plain and under AddressSanitizer + UBSan, the PLAY page's firmware, the release tooling, and the web pages' own tests
# when node is there.
# The whole suite is tests/run_tests.sh. Run from the repo root after ./build.sh:
#   sh tests/quick_tests.sh
set -e
cd "$(dirname "$0")/.."
[ -f build/felucca.fwsc ] || { echo "run ./build.sh first"; exit 1; }
OUT=build/host
mkdir -p "$OUT"
INC="-Ibuild/gen -Ifirmware/src -Ifirmware/hal"
echo "== kid mode: panel, STEPS, SONGS, MAGIC, the grown-up menu, the volume cap, fuzz"
${CC:-cc} -O2 -w $INC -o "$OUT/kid_sim" tests/kid_sim.c -lm
"$OUT/kid_sim" "$OUT"
echo "== kid mode under ASan + UBSan"
${CC_UB:-${CC:-cc}} -O1 -g -w -fsanitize=address,undefined -fno-sanitize=shift-base,signed-integer-overflow \
    -fno-sanitize-recover=all $INC -o "$OUT/kid_sim_san" tests/kid_sim.c -lm
"$OUT/kid_sim_san" "$OUT"
echo "== the PLAY page's firmware (firmware/host/emu.c) on the host"
${CC:-cc} -O2 -w $INC -o "$OUT/emu_native" tests/emu_native.c -lm
"$OUT/emu_native"
echo "== the version from the commit messages (tools/next_version.py)"
python3 tests/next_version_test.py
echo "== which changes need a build (tools/ci_changes.py)"
python3 tests/ci_changes_test.py
if command -v node >/dev/null 2>&1; then
    echo "== web pages: editor protocol, samples, packages, update protocol"
    node web/test_web.mjs
    if [ -f build/emu/kidfm-emu.wasm ]; then
        echo "== the PLAY page's firmware in WebAssembly: the same screen and sound as on the host"
        node tests/emu_test.mjs build/emu/kidfm-emu.wasm "$OUT/emu_native"
    else
        echo "== skip the PLAY page's WebAssembly (python3 tools/build_emu.py)"
    fi
else
    echo "== skip web tests (no node)"
fi
echo "QUICK TESTS PASSED"
