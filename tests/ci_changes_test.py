#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2027 bgfraser (kidfm)
"""tools/ci_changes.py: which changes ci.yml may leave the builds and the tests out for."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import ci_changes  # noqa: E402

bad = 0


def check(what, ok):
    global bad
    print(f"ci_changes: {what:<76} {'ok' if ok else 'FAIL'}")
    bad += not ok


v = ci_changes.verdict
check("a manual alone: docs", v(["KIDFM.md"]) == "docs")
check("manuals, the hub's card, a picture, a licence: docs",
      v(["README.md", "BUILDING.md", "fmhub.json", "assets/kidfm/hero.png", "LICENSE", "LICENSES/fonts"]) == "docs")
check("nothing changed (or the list could not be had): code", v([]) == "code" and v(["", "  "]) == "code")
check("a manual and a source file: code", v(["KIDFM.md", "firmware/src/kid.c"]) == "code")
for name in ("firmware/src/kid.c", "tests/kid_sim.c", "tools/ci_changes.py", "web/kidfm/play.html", "web/kidfm/site.css",
             "web/EDITOR_PROTOCOL.md", "firmware/NOTES.md", ".github/workflows/ci.yml", ".github/workflows/site.yml",
             ".github/actions/setup/action.yml", "build.sh", "assets/icons.png", "assets/kidfm/sub/x.png",
             "assets/samples-cc0/kick.wav", "fmhub.json.bak", "sub/fmhub.json", "README.md/x", "LICENSES/a/b"):
    check(f"{name}: code", v([name]) == "code")
r = subprocess.run([sys.executable, str(ROOT / "tools" / "ci_changes.py")], input="README.md\nfmhub.json\n",
                   capture_output=True, text=True)
check("from the command line: docs", r.returncode == 0 and r.stdout == "docs\n")
r = subprocess.run([sys.executable, str(ROOT / "tools" / "ci_changes.py")], input="", capture_output=True, text=True)
check("from the command line, nothing on the input: code", r.returncode == 0 and r.stdout == "code\n")
print("ci_changes: FAIL" if bad else "ci_changes: PASS")
sys.exit(1 if bad else 0)
