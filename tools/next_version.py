#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""kidfm's next version, from its commit messages (Conventional Commits 1.0 and semantic versioning).

  tools/next_version.py lint "feat(jam): a ninth pad"
        is this a conventional subject? (.github/workflows/pr-title.yml asks it of a pull request's title)
  tools/next_version.py next [--bump auto|patch|minor|major] [--changes FILE]
        the version after the nearest v* tag, from the commits since; prints previous=, version=, tag=, bump=
  tools/next_version.py notes --version X.Y.Z --previous vA.B.C --changes FILE --package build/kidfm-X.Y.Z.fwsc
        the text of the release (.github/workflows/release.yml)

A commit moves the version by its type: a breaking change (a "!" before the colon, or a "BREAKING CHANGE:" footer)
moves the major number, feat the minor, fix / perf / revert the patch. The other types (docs, test, ci, build, chore,
refactor, style) move nothing: with only those since the last tag there is nothing to release, unless --bump says so.
Tags are vX.Y.Z; the two-part tags of the first releases (v1.0) count as X.Y.0.
"""
import argparse
import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path

TYPES = ("feat", "fix", "perf", "revert", "docs", "test", "ci", "build", "chore", "refactor", "style")
SUBJECT = re.compile(r"(?P<type>[a-z]+)(?:\((?P<scope>[^()\s][^()]*)\))?(?P<bang>!)?: (?P<desc>\S.*)")
FOOTER = re.compile(r"^BREAKING[ -]CHANGE: \S", re.M)
TAG = re.compile(r"v(\d+)\.(\d+)(?:\.(\d+))?")
ORDER = {None: 0, "patch": 1, "minor": 2, "major": 3}
BUMP = {"feat": "minor", "fix": "patch", "perf": "patch", "revert": "patch"}


def parse(subject, body=""):
    """(type, scope, breaking, description) of a conventional commit, or None."""
    m = SUBJECT.fullmatch(subject.strip())
    if not m or m["type"] not in TYPES:
        return None
    return m["type"], m["scope"], bool(m["bang"] or FOOTER.search(body)), m["desc"].strip()


def lint(subject):
    """None when the subject is a conventional one, else what is wrong with it."""
    if parse(subject):
        return None
    m = SUBJECT.fullmatch(subject.strip())
    if m:
        return f'"{m["type"]}" is not one of the types: {", ".join(TYPES)}'
    return ('not a conventional commit subject. Write it as "type: what changed" or "type(scope): what changed", '
            f'with a "!" before the colon for a breaking change. The types: {", ".join(TYPES)}')


def bump_of(commits):
    """The largest move the commits ask for: "major", "minor", "patch" or None. commits: (subject, body) pairs."""
    best = None
    for subject, body in commits:
        p = parse(subject, body)
        if not p:
            continue
        b = "major" if p[2] else BUMP.get(p[0])
        if ORDER[b] > ORDER[best]:
            best = b
    return best


def parse_tag(tag):
    m = TAG.fullmatch(tag)
    if not m:
        raise SystemExit(f"tag {tag}: not vX.Y.Z (or vX.Y)")
    return int(m[1]), int(m[2]), int(m[3] or 0)


def bumped(version, bump):
    x, y, z = version
    return {"major": (x + 1, 0, 0), "minor": (x, y + 1, 0), "patch": (x, y, z + 1)}[bump]


def changes_md(commits):
    """The commits as the sections of a release's notes. commits: (hash, subject, body) triples, newest first."""
    sections = {"Breaking changes": [], "New": [], "Fixes": [], "Other commits": []}
    for h, subject, body in commits:
        p = parse(subject, body)
        if not p:
            sections["Other commits"].append(f"- {subject.strip()} ({h[:7]})")
            continue
        kind, scope, breaking, desc = p
        line = f"- {'**' + scope + ':** ' if scope else ''}{desc} ({h[:7]})"
        if breaking:
            sections["Breaking changes"].append(line)
        elif kind == "feat":
            sections["New"].append(line)
        elif kind in ("fix", "perf", "revert"):
            sections["Fixes"].append(line)
    out = [f"### {title}\n\n" + "\n".join(lines) for title, lines in sections.items() if lines]
    return "\n\n".join(out) if out else "Nothing that changes what the firmware does."


def git(*args):
    return subprocess.run(["git", *args], check=True, capture_output=True, text=True).stdout


def cmd_next(a):
    try:
        prev = git("describe", "--tags", "--abbrev=0", "--match", "v[0-9]*", "HEAD").strip()
    except subprocess.CalledProcessError:
        raise SystemExit("no v* tag before HEAD (a shallow clone? fetch the history and the tags)")
    log = git("log", "--no-merges", "--format=%H%x1f%s%x1f%b%x1e", f"{prev}..HEAD")
    commits = [tuple(part.strip("\n") for part in rec.split("\x1f")) for rec in log.split("\x1e") if rec.strip()]
    if not commits:
        raise SystemExit(f"nothing to release: HEAD is {prev}")
    bump = bump_of([(s, b) for _, s, b in commits]) if a.bump == "auto" else a.bump
    if not bump:
        raise SystemExit(f"nothing to release: no feat, fix, perf or breaking commit among the {len(commits)} since "
                         f"{prev} (run with --bump patch to release them all the same)")
    version = ".".join(map(str, bumped(parse_tag(prev), bump)))
    if git("tag", "--list", f"v{version}").strip():
        raise SystemExit(f"tag v{version} exists already")
    if a.changes:
        Path(a.changes).write_text(changes_md(commits) + "\n")
    print(f"previous={prev}\nversion={version}\ntag=v{version}\nbump={bump}")


NOTES = """\
kidfm {version} is a firmware that turns the M-VAVE FM-1 into a groovebox a child can use: SLOOP with a kid mode on \
top, and the full SLOOP still inside, behind a grown-up lock.

> **Unofficial custom firmware, installed at your own risk, with no warranty.** A failed install can leave an FM-1 \
unable to start. Read the [disclaimer](https://github.com/{repo}/blob/main/DISCLAIMER.md) first.

## Changes since {previous}

{changes}

## Install

<https://{owner}.github.io/{name}/install/> (Chrome or Edge on a computer), or install `{file}` below with M-Flasher \
on an FM-1 that has m-bootloader. The [README](https://github.com/{repo}#install) describes both routes, the ways \
back, and what has been tried on a real FM-1.

## Files

| File | SHA-256 |
| --- | --- |
| `{file}` | `{sha}` |

GitHub built this package from the `v{version}` tag with [fm1-build](https://github.com/zvenson/fm1-build), the \
FM-1 Firmware Hub's shared build workflow, which signed its build provenance: \
`gh attestation verify {file} --repo {repo} --signer-workflow zvenson/fm1-build/.github/workflows/build.yml`. \
The host test suite passed on that commit{run}; no FM-1 takes part in that. kidfm is \
GPL-3.0-only, built on [SLOOP](https://github.com/isod89/sloop-fm1) by isod89 and \
[Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita, Hügelton Instruments.
"""


def cmd_notes(a):
    pkg = Path(a.package)
    repo = os.environ.get("GITHUB_REPOSITORY", "bgfraser/kidfm")
    owner, name = repo.split("/", 1)
    run = ""
    if os.environ.get("GITHUB_RUN_ID"):
        run = f" ([the release's run]({os.environ.get('GITHUB_SERVER_URL', 'https://github.com')}/{repo}/actions/" \
              f"runs/{os.environ['GITHUB_RUN_ID']}))"
    sys.stdout.write(NOTES.format(version=a.version, previous=a.previous, changes=Path(a.changes).read_text().strip(),
                                  repo=repo, owner=owner, name=name, file=pkg.name, run=run,
                                  sha=hashlib.sha256(pkg.read_bytes()).hexdigest()))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("lint")
    p.add_argument("subject")
    p = sub.add_parser("next")
    p.add_argument("--bump", choices=("auto", "patch", "minor", "major"), default="auto")
    p.add_argument("--changes", metavar="FILE", help="write the commits, as the sections of the release's notes")
    p = sub.add_parser("notes")
    for opt in ("version", "previous", "changes", "package"):
        p.add_argument("--" + opt, required=True)
    a = ap.parse_args(argv)
    if a.cmd == "lint":
        err = lint(a.subject)
        if err:
            raise SystemExit(f"{a.subject!r}: {err}")
        print("ok")
    elif a.cmd == "next":
        cmd_next(a)
    else:
        cmd_notes(a)


if __name__ == "__main__":
    main()
