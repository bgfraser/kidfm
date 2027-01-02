# Building SLOOP

The build makes three files in `build/`:

| File | What |
| --- | --- |
| `felucca.bin` | the firmware app |
| `loader/ota.bin` | the update loader |
| `felucca.fwsc` | the installable package (app + loader) |

## Windows (WSL)

`INSTALL-SLOOP.bat` builds in a WSL distribution and opens the installer on
`http://localhost:8766/webapp/installer/`. It needs Python 3 with Pillow on Windows, a WSL
distribution with the JieLi toolchain, and the three SDK files (below) in `build/deps/ac79`.
Set `SLOOP_WSL_DISTRO` (default `Ubuntu`) and `SLOOP_TOOLCHAIN` (a Linux path, default
`/root/.jieli/toolchain`) if yours differ.

## Prerequisites (macOS)

- Python 3 with Pillow: `pip3 install Pillow`
- Docker Desktop. The JieLi toolchain is Linux x86-64 only; the build runs each tool in a
  `linux/amd64` `debian:bookworm-slim` container (Rosetta on Apple silicon). Keep the source
  tree in a folder Docker can share, e.g. under `/Users`.
- The JieLi Linux toolchain (clang 4.0.1 for pi32v2, from JieLi's package server):

  ```
  tools/get_toolchain.sh            # installs to ~/.jieli/toolchain
  ```

- The JieLi AC79 SDK (Apache-2.0). The package uses three of its files
  (`cpu/wl82/tools/uboot.boot`, `cfg_tool.bin`, `cfg/eq_cfg_hw.bin`); they are not part of this tree.

  ```
  git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 \
      https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
  ```

- Node.js (optional, for the web tests).

On Linux x86-64 the toolchain runs natively and Docker is not needed.

## Build

```
./build.sh
```

`JIELI_TOOLCHAIN` and `AC79_SDK` override the default locations
(`~/.jieli/toolchain`, `~/fw-AC79_AIoT_SDK`).

`./build.sh --release 1.2.0` makes a release build: the version string becomes `KIDFM 1.2.0` and the
package is `build/kidfm-1.2.0.fwsc` (`1.2.0-beta` gives `KIDFM 1.2.0-BETA`). A build without `--release`
calls itself `KIDFM DEV`. The package identity is kidfm's own, `FM-1_54336`, in every build (SLOOP's release
builds are `FM-1_9XY`).

The SLOOP menu shows the build date. With `SOURCE_DATE_EPOCH` set (seconds since 1970, UTC) the build uses that
date in place of the day's, so one commit gives the same package on any day and on any machine. A release is
built with the date of its commit, and can be rebuilt to compare:

```
git checkout v1.2.0
SOURCE_DATE_EPOCH=$(git log -1 --format=%ct) ./build.sh --release 1.2.0
shasum -a 256 build/kidfm-1.2.0.fwsc     # the SHA-256 in the release's notes
```

`FELUCCA_STRICT=1` stops the build where it would otherwise carry on with a warning: SDK files that differ
from the reference, or a flash so full that the boot logo is swapped for text.

Build options (environment, `0` or `1`; defaults in `firmware/src/felucca.c`):

| Flag | Default | |
| --- | --- | --- |
| `FELUCCA_FLASH` | 1 | settings, presets and projects in flash |
| `FELUCCA_OTA` | 1 | update entry (needs `FELUCCA_FLASH`) |
| `FELUCCA_CDC` | 1 | USB serial console |
| `FELUCCA_UAC` | 1 | USB audio input: the master output, 44.1 kHz stereo (after Felucca 1.0) |
| `FELUCCA_UART` | 1 | TRS MIDI IN (the 3.5 mm jack) |

## Samples

The CC0 instrument samples that the SAMPLE engine uses are in `assets/samples-cc0/`
(Versilian Studios, see `ATTRIBUTION.txt` there). `tools/fetch_cc0.py` downloads them
again from the source repositories. Without that folder the build still works and the
SAMPLE engine has only the generated drum kit.

## Tests

```
tests/run_tests.sh
```

Runs the host tests (flash storage, user presets, MIDI parser, update entry, update
loader, a DSP render, the 4-track mix, project formats, the SLICER, the regression suite,
the command-line installer) and, with Node.js, the web page tests. Run it after `./build.sh`
(it uses `build/` and needs `AC79_SDK` set as for the build).

The regression suite (`tests/regress.c`) renders every engine and preset and compares a
hash of each render with `tests/golden.txt`; it also checks levels, voices and the CPU
cost (`tests/cpu_baseline.txt`, `tests/target_budget.txt`). The host CPU cost is relative
to the idle + drums mix, counted by the kernel on macOS and under callgrind on Linux when
valgrind is installed (exact, about 45 s more); without either it is timed, a rough check.
After an intended change of the sound, `GOLDEN_UPDATE=1 sh tests/run_tests.sh` rewrites
the hashes; `BUDGET_UPDATE=1` does the same for the cost files.

`tests/quick_tests.sh` is the short version, about a minute: the kid mode's simulator, plain and under
AddressSanitizer and UBSan, the PLAY page's firmware on the host (`tests/emu_native.c`), the tests of the release
tooling (`tests/next_version_test.py`), and the web page tests when Node.js is there, with the PLAY page's
WebAssembly against the host build when it has been made (see *kidfm in the browser* below).

## Continuous integration and releases

The workflows are in `.github/workflows/`. They run on GitHub's `ubuntu-24.04` runners, where JieLi's toolchain
runs as it is. `.github/actions/setup` installs what a build needs, each download pinned and checked: Pillow by
the hash of its wheel, the toolchain by its SHA-256, the SDK by the commit of its tag. The actions themselves are
pinned to commits.

| Workflow | When | What |
| --- | --- | --- |
| `ci.yml` | a pull request is opened or updated | builds the firmware and the PLAY page's WebAssembly, runs `tests/quick_tests.sh` |
| `ci.yml` | a merge to `main` | builds the firmware and the PLAY page's WebAssembly, runs the whole suite, `tests/run_tests.sh` |
| `pr-title.yml` | a pull request is opened, updated or renamed | checks that its title is a Conventional Commits subject |
| `release.yml` | run by hand | works out the next version, builds and tests that release, tags and publishes it |
| `publish.yml` | started by `release.yml`, on the new tag | has the package built and signed by the hub's shared workflow, and attached to the release |
| `site.yml` | after a release, or run by hand | builds the PLAY page's WebAssembly from `main` and the site around a release's package, and deploys it to GitHub Pages |

Each run of `ci.yml` keeps its package for two weeks (`kidfm-dev-<commit>`, a `KIDFM DEV` build).

A change to nothing but documents builds and tests nothing. `tools/ci_changes.py` decides, from the names of the
changed files: the Markdown files at the top of the repository, the licences, `fmhub.json` and the pictures in
`assets/kidfm/` are documents, and anything else, or a list GitHub could not give, is not. The job still runs
and ends green, because it is the check a merge waits for, and says in its summary that it left the work out.
Such a run keeps no package, and `release.yml` does not take it as a run of the suite: a release made while the
newest commit on `main` is one of documents runs the whole suite itself, as does one made after the two weeks for which the merge's package is kept.

### Commit messages and versions

A pull request is merged by squashing, as one commit that takes the pull request's title, so the title is what
counts. It is a [Conventional Commits](https://www.conventionalcommits.org/) subject: a type, a scope in brackets
if wanted, a colon and what changed.

| Subject | Moves |
| --- | --- |
| `fix: …`, `perf: …`, `revert: …` | the patch number: 1.2.0 becomes 1.2.1 |
| `feat: …` | the minor number: 1.2.1 becomes 1.3.0 |
| a `!` before the colon (`feat!: …`), or a `BREAKING CHANGE:` footer | the major number: 1.3.0 becomes 2.0.0 |
| `docs:`, `test:`, `ci:`, `build:`, `chore:`, `refactor:`, `style:` | nothing |

`tools/next_version.py next` prints the version that the commits since the last `v*` tag give, and stops when
none of them moves it. The two-part tags of the first releases count as `X.Y.0`, so the release after `v1.0` is
`v1.0.1` or `v1.1.0`. A breaking change is one a family would notice in a bad way: songs or settings that no
longer open, or a button that does something else.

### Making a release

Actions > release > Run workflow, on `main`. The workflow refuses anyone but the repository's owner and any
branch but `main`.

1. Run it as it starts, with **dry_run** ticked. It works out the version (or takes the step chosen under
   **bump**), builds that release, tests it, and stops there. The package is kept with the run and its SHA-256 is
   in the run's summary.
2. Download that package and try it on an FM-1. No workflow can do this part.
3. Run it again with **dry_run** unticked. It builds the same commit to the same bytes (the SHA-256 in the summary
   is the one of step 1), tags the commit `vX.Y.Z` with a release that has the notes made from the commits, and
   starts `publish.yml` on that tag. There the package is built once more, signed and attached to the release.
   `release.yml` waits for that, checks that the release's package is its own to the byte and that the signature
   holds, marks the release as the latest, and deploys the site with the new package.

The whole suite runs once for a commit. `ci.yml` ran it when the commit was merged, on a build that differs from
the release in its version text alone, so a release run whose commit has that run green builds the release, runs
`tests/quick_tests.sh` on it and is done in a few minutes; its summary links the run it relied on. When there is
no such run, because it is still going, failed or was cancelled, the release run runs the whole suite itself.

The package of a release is built and signed by [fm1-build](https://github.com/zvenson/fm1-build), the shared
workflow of [The Firmware Hub](https://thefirmwarehub.com/), which `publish.yml` calls. The hub shows a firmware as
built from source only when that workflow signed its package, for a tag: a project's own workflow could put anything
into the file, and the shared one only checks out the tagged source, installs the pinned toolchain and runs
`build.sh`. `publish.yml` gives it the SHA-256 of the package `release.yml` built and tested as its test, so a package
of any other bytes is neither signed nor released. kidfm's own workflows sign nothing, so a package has the one
attestation (that of 1.0.1 is by `release.yml` itself, which the hub does not count). Anyone can check where a
released package came from with

```sh
gh attestation verify kidfm-X.Y.Z.fwsc --repo bgfraser/kidfm \
    --signer-workflow zvenson/fm1-build/.github/workflows/build.yml
```

The shared workflow is called by its tag (`@v2`) where every other action is pinned to a commit: the hub trusts it by
that tag, which is part of the signature, and its maker does not move a tag. The jobs that can write to the
repository run none of its code.

If `publish.yml` fails, the tag and a release without a package are there already. Run the failed jobs of the
`release.yml` run again (it leaves the release as it is and starts `publish.yml` once more), or run `publish.yml` by
hand on the tag with the SHA-256 from the release's notes. A tag is not moved or deleted, so a release that cannot be
completed is deleted by hand and its number is passed over.

What a release says has been tried on hardware is in `README.md` (Status) and `DISCLAIMER.md`, which are edited by
hand in the pull requests before it. `site.yml`, run by hand, puts the site up again with the latest release's
package and the pages as they are on `main`, for a correction to the manual between releases.

### Repository settings

The workflows rely on settings that live outside the tree; `.github/rulesets/` has the three rulesets as GitHub
exports and imports them (Settings > Rules > Rulesets > Import a ruleset).

- `main-owner-only.json`: only the repository's owner can change `main`.
- `main-pull-requests.json`: `main` changes by a squashed pull request whose two checks (`build and test`,
  `conventional title`) have passed; no force push, no deletion.
- `release-tags.json`: a `v*` tag is not moved or deleted once made.
- Pull requests: squash merging only, the commit taking the pull request's title.
- Pages: deployed by GitHub Actions (`site.yml`), not from a branch.

## kidfm in the browser

The site's PLAY page runs the firmware itself: `firmware/host/emu.c` is the kid mode on the harness the UI tests
use (the real UI, sequencer and sound over a framebuffer and doubles for the panel), with the songs kept in RAM
by `project.c`'s own capture and apply, behind a dozen calls for the buttons, keys, knobs, screen, lights and
sound. `tools/build_emu.py` compiles it to WebAssembly with Emscripten; no JieLi toolchain or SDK is needed:

```sh
python3 tools/build_emu.py 1.3.0          # build/emu/kidfm-emu.wasm; the version is what its screens show
# without Emscripten installed, its container compiles; it has no Pillow, so without a ./build.sh before it
# the generated headers are made first: python3 tools/build_emu.py --headers
docker run --rm -v "$PWD":/src -w /src emscripten/emsdk:4.0.10 python3 tools/build_emu.py 1.3.0
python3 web/kidfm/make_site.py build/felucca.fwsc 1.3.0 /tmp/site && python3 -m http.server -d /tmp/site
```

`web/kidfm/emu-worklet.js` holds the firmware in the page's audio thread, so the sound's clock is the firmware's
clock as in the tests (a UI pass every 22 blocks of 32 samples), and sends the screen and the lights to
`web/kidfm/play.html`, which draws them and sends back what is pressed. `tests/emu_native.c` drives the same
calls on the host and checks what they do; `tests/emu_test.mjs` runs the same session through the page's adapter
on the WebAssembly build and requires the same screen and the same sound, to the pixel and the sample. The
workflows build the WebAssembly in Emscripten's container, pinned by digest. The published page is compiled from
`main` when the site is built, with the release's version on its screens, so between a merge and the next
release a site put up by hand shows what is on `main`.

What the page is not: it has no flash (songs and settings are gone when it is closed), no USB or MIDI, and the
full SLOOP behind the grown-ups menu runs on the test harness's storage doubles, so it is a glimpse only.

## Browser audio preview

The browser preview uses the firmware's DSP and sequencer with RAM-backed user samples.
It requires Python 3, a host C compiler, Node.js for tests, and Emscripten (`brew install emscripten` on macOS).
It does not need the JieLi toolchain, AC79 SDK, Docker, or an FM-1.

```sh
python3 tools/build_preview.py
tests/run_preview_tests.sh
```

The build produces `build/preview/sloop-preview.wasm`. The tests compare all twelve engines sample by sample
against the same adapter compiled for the host and verify sequencing, live mixer changes, stop, and user samples.
`web/make_site.py` includes the preview and caches it for the site app when the WASM build is present:

```sh
# Use a release package downloaded from isod89/sloop-fm1, or your own firmware build.
python3 web/make_site.py build/releases/sloop-2.6.fwsc 2.6 build/site
python3 -m http.server 8766 --bind 127.0.0.1 --directory build/site
```

Open `http://localhost:8766/webapp/editor/?mock=1`, **Connect**, then **Play loop** to hear all four tracks.
**Show preview** opens the piano/pads, volume and editable sequence; **Hide preview** folds them while
playback continues. The piano keys and labeled computer keys audition the selected track.
The audio controls are available only in simulated mode. The physical-device editor continues to use Web MIDI.
The standalone downloaded HTML editor does not include the WASM asset.

## Install

On Windows, `INSTALL-SLOOP.bat` builds and opens the web installer (Chrome or Edge). The
`.fwsc` of each release is on the GitHub releases page.

From the command line (needs `pip3 install mido python-rtmidi`):

```
python3 tools/fm1_install.py build/felucca.fwsc
python3 tools/fm1_install.py --info          # identity of the connected FM-1
```

Or, to install your own build from the web installer, make a local copy of the site and open it from `localhost`
(Web MIDI needs a secure context):

```
python3 web/make_site.py build/felucca.fwsc dev /tmp/felucca-site
cd /tmp/felucca-site && python3 -m http.server 8000
# open http://localhost:8000/webapp/installer/
```

Installing firmware is at your own risk. If an install fails and the FM-1 no longer
starts, recovery needs [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).
