#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/next_version.py: the subjects it takes, the version each kind of commit gives, and a run on a small
repository made for the test.   python3 tests/next_version_test.py"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import next_version as nv  # noqa: E402

TOOL = str(ROOT / "tools" / "next_version.py")
fails = 0


def ok(cond, what):
    global fails
    if not cond:
        fails += 1
        print("FAIL", what)


# subjects
for s in ("feat: a ninth JAM pad", "fix(jam): the sweep stops at the top", "feat(kid)!: MAGIC moves to SAVE",
          "docs: the manual's install section", "chore: bump the toolchain pin", "perf: a cheaper filter",
          "revert: the ninth JAM pad", "fix: a release (#12)"):
    ok(nv.lint(s) is None, f"lint takes {s!r}")
for s in ("kidfm 1.0", "Fix the sweep", "feat:no space", "feat: ", "feature: a pad", "feat(): empty scope",
          "FEAT: shouting", 'Revert "feat: a ninth JAM pad"', ": nothing", "feat(jam) : a space"):
    ok(nv.lint(s) is not None, f"lint refuses {s!r}")
ok(nv.parse("feat(jam): a pad") == ("feat", "jam", False, "a pad"), "parse: type, scope, description")
ok(nv.parse("fix!: gone")[2], "parse: ! is breaking")
ok(nv.parse("fix: gone", "why\n\nBREAKING CHANGE: songs of 0.x no longer open")[2], "parse: the footer is breaking")
ok(nv.parse("fix: gone", "BREAKING-CHANGE: the same with a hyphen")[2], "parse: the footer with a hyphen")
ok(not nv.parse("fix: gone", "this is not a BREAKING CHANGE: it is in a sentence")[2], "parse: the footer starts a line")

# the move each set of commits asks for
ok(nv.bump_of([("docs: a", ""), ("chore: b", "")]) is None, "docs and chore: nothing")
ok(nv.bump_of([("docs: a", ""), ("fix: b", "")]) == "patch", "fix: patch")
ok(nv.bump_of([("perf: a", "")]) == "patch", "perf: patch")
ok(nv.bump_of([("fix: a", ""), ("feat: b", ""), ("fix: c", "")]) == "minor", "feat: minor")
ok(nv.bump_of([("feat: a", ""), ("fix!: b", "")]) == "major", "!: major")
ok(nv.bump_of([("docs: a", "BREAKING CHANGE: b")]) == "major", "footer: major, whatever the type")
ok(nv.bump_of([("kidfm 1.0", ""), ("Merge branch 'x'", "")]) is None, "unconventional subjects: nothing")

# versions and tags
ok(nv.parse_tag("v1.0") == (1, 0, 0), "v1.0 is 1.0.0")
ok(nv.parse_tag("v1.12.3") == (1, 12, 3), "v1.12.3")
for bad in ("1.0.0", "v1", "v1.0.0-rc1", "v2.1hotfix", "v1.0.0.0"):
    try:
        nv.parse_tag(bad)
        ok(False, f"parse_tag refuses {bad}")
    except SystemExit:
        pass
ok(nv.bumped((1, 0, 0), "patch") == (1, 0, 1), "patch")
ok(nv.bumped((1, 9, 4), "minor") == (1, 10, 0), "minor resets the patch")
ok(nv.bumped((1, 9, 4), "major") == (2, 0, 0), "major resets both")

# the notes' sections
md = nv.changes_md([("a" * 40, "feat(jam): a pad", ""), ("b" * 40, "fix: a click", ""), ("c" * 40, "docs: typo", ""),
                    ("d" * 40, "feat!: MAGIC moves", ""), ("e" * 40, "tidy up", "")])
ok(md.index("### Breaking changes") < md.index("### New") < md.index("### Fixes") < md.index("### Other commits"),
   "sections in order")
ok("- **jam:** a pad (aaaaaaa)" in md and "- a click (bbbbbbb)" in md and "- MAGIC moves (ddddddd)" in md, "lines")
ok("typo" not in md and "- tidy up (eeeeeee)" in md, "docs left out, an unconventional subject kept")
ok(nv.changes_md([("c" * 40, "docs: typo", "")]).startswith("Nothing that changes"), "only docs")

# a repository of its own: the tool as the release workflow runs it
ENV = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@example.invalid", "GIT_COMMITTER_NAME": "t",
       "GIT_COMMITTER_EMAIL": "t@example.invalid", "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_SYSTEM": os.devnull}
for k in ("GITHUB_REPOSITORY", "GITHUB_RUN_ID", "GITHUB_SERVER_URL"):
    ENV.pop(k, None)


def sh(repo, *cmd):
    return subprocess.run(cmd, cwd=repo, env=ENV, capture_output=True, text=True)


def commit(repo, subject, body=""):
    r = sh(repo, "git", "commit", "-q", "--allow-empty", "-m", subject, *(("-m", body) if body else ()))
    assert r.returncode == 0, r.stderr


def nxt(repo, *args):
    r = sh(repo, sys.executable, TOOL, "next", *args)
    return r.returncode, dict(ln.split("=", 1) for ln in r.stdout.splitlines() if "=" in ln), r.stderr


with tempfile.TemporaryDirectory() as tmp:
    repo = Path(tmp)
    assert sh(repo, "git", "init", "-q", "-b", "main").returncode == 0
    commit(repo, "SLOOP 2.8.5")
    sh(repo, "git", "tag", "v2.8.5")                     # the tags of the firmware kidfm is forked from stay behind it
    commit(repo, "kidfm 1.0")
    sh(repo, "git", "tag", "-a", "v1.0", "-m", "kidfm 1.0")
    rc, out, err = nxt(repo)
    ok(rc != 0 and "nothing to release" in err, "at the tag: nothing to release")
    commit(repo, "docs: the manual")
    commit(repo, "ci: workflows")
    rc, out, err = nxt(repo)
    ok(rc != 0 and "no feat, fix, perf or breaking" in err, "docs and ci only: nothing to release")
    rc, out, err = nxt(repo, "--bump", "patch")
    ok(rc == 0 and out.get("version") == "1.0.1" and out.get("previous") == "v1.0", "forced patch: 1.0.1 after v1.0")
    commit(repo, "fix(jam): a click at the end of a sweep")
    rc, out, err = nxt(repo)
    ok(rc == 0 and out.get("version") == "1.0.1" and out.get("bump") == "patch", "a fix: 1.0.1")
    commit(repo, "feat: a ninth JAM pad (#3)")
    rc, out, err = nxt(repo, "--changes", "changes.md")
    ok(rc == 0 and out.get("tag") == "v1.1.0" and out.get("bump") == "minor", "a feat: v1.1.0")
    changes = (repo / "changes.md").read_text()
    ok("### New" in changes and "a ninth JAM pad (#3)" in changes and "### Fixes" in changes and "manual" not in changes,
       "the changes file")
    sh(repo, "git", "tag", "v1.1.0")
    commit(repo, "fix: the volume cap", "BREAKING CHANGE: the grown-up settings start again")
    rc, out, err = nxt(repo)
    ok(rc == 0 and out.get("version") == "2.0.0" and out.get("previous") == "v1.1.0", "a breaking footer: 2.0.0")
    rc, out, err = nxt(repo, "--bump", "minor")
    ok(rc == 0 and out.get("version") == "1.2.0", "--bump minor overrides the commits")
    sh(repo, "git", "tag", "v2.0.0", "HEAD~1")           # (a tag of that name somewhere else)
    sh(repo, "git", "tag", "-d", "v1.1.0")
    rc, out, err = nxt(repo, "--bump", "major")
    ok(rc == 0 and out.get("version") == "3.0.0", "the nearest tag is the base (v2.0.0, one commit back)")
    pkg = repo / "kidfm-1.1.0.fwsc"
    pkg.write_bytes(b"package")
    r = sh(repo, sys.executable, TOOL, "notes", "--version", "1.1.0", "--previous", "v1.0", "--changes", "changes.md",
           "--package", str(pkg))
    ok(r.returncode == 0 and "kidfm 1.1.0 is a firmware" in r.stdout and "## Changes since v1.0" in r.stdout
       and "| `kidfm-1.1.0.fwsc` | `bc4a71180870f7945155fbb02f4b0a2e3faa2a62d6d31b7039013055ed19869a` |" in r.stdout
       and "--signer-workflow zvenson/fm1-build/.github/workflows/build.yml" in r.stdout
       and "{" not in r.stdout and "the release's run" not in r.stdout, "the release's notes")
    r = subprocess.run([sys.executable, TOOL, "notes", "--version", "1.1.0", "--previous", "v1.0", "--changes",
                        "changes.md", "--package", str(pkg)], cwd=repo, capture_output=True, text=True,
                       env={**ENV, "GITHUB_REPOSITORY": "someone/fork", "GITHUB_RUN_ID": "42"})
    ok("https://github.com/someone/fork/actions/runs/42" in r.stdout and "https://someone.github.io/fork/install/"
       in r.stdout, "the notes name the repository and the run they come from")
    r = sh(repo, sys.executable, TOOL, "lint", "Fix stuff")
    ok(r.returncode != 0 and "not a conventional commit subject" in r.stderr, "lint, from the command line")
    r = sh(repo, sys.executable, TOOL, "lint", "fix: stuff; $(touch pwned) `id`")
    ok(r.returncode == 0 and not (repo / "pwned").exists(), "a subject is text, whatever is in it")

print("next_version: FAIL" if fails else "next_version: lint, bumps, tags, notes, a repository of its own PASS")
sys.exit(1 if fails else 0)
