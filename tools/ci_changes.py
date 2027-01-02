#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2027 bgfraser (kidfm)
"""What a change needs from .github/workflows/ci.yml: the names of the changed files on standard input, one a line,
and on standard output one word:

  docs   every file is text or a picture that no build and no test reads: the firmware build, the PLAY page's
         build and the tests are left out
  code   anything else, a list that is empty or cannot be judged included: everything runs

The list of what counts as docs is short on purpose. A file is added to it only when nothing that ci.yml runs
reads it.
"""
import fnmatch
import sys

DOCS = ("*.md",                    # the manuals and notes at the top of the repository (web/kidfm/make_site.py reads
                                   # KIDFM.md and DISCLAIMER.md, for the site: site.yml, not ci.yml)
        "LICENSE", "LICENSES/*",
        "fmhub.json",              # kidfm's card on The Firmware Hub
        "assets/kidfm/*.png")      # the site's and the README's pictures


def is_doc(name):
    # (fnmatch's * crosses "/": a pattern without a "/" is for the top of the repository only)
    return any(fnmatch.fnmatchcase(name, p) and name.count("/") == p.count("/") for p in DOCS)


def verdict(names):
    names = [n.strip() for n in names if n.strip()]
    return "docs" if names and all(is_doc(n) for n in names) else "code"


if __name__ == "__main__":
    print(verdict(sys.stdin.read().splitlines()))
