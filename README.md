# kidfm

**A firmware for the M-VAVE FM-1 that turns it into a groovebox a child can use.**

kidfm powers the FM-1 on in a *kid mode*: four coloured tracks, one button to record a loop, keys that are locked to a scale so there are no wrong notes, a MAGIC button that makes up a pattern, and a JAM screen of big hold-a-key effects. The complete [SLOOP](https://github.com/isod89/sloop-fm1) 2.8.5 groovebox it is built on stays inside, behind a three-button combination that a grown-up holds.

![Four kidfm screens: the tracks, the step grid, the JAM effects and the song slots](assets/kidfm/hero.png)

> **Unofficial custom firmware, installed at your own risk.** kidfm is not made, endorsed or supported by M-VAVE, and it comes with no warranty. A failed install can leave an FM-1 unable to start. Read [DISCLAIMER.md](DISCLAIMER.md) before you install it.

- **Try it in the browser:** <https://bgfraser.github.io/kidfm/play/> (the firmware itself, no FM-1 needed)
- **Install:** <https://bgfraser.github.io/kidfm/install/> (Chrome or Edge, on a computer)
- **Site and manual:** <https://bgfraser.github.io/kidfm/>
- **Package:** the `.fwsc` file of the latest [release](https://github.com/bgfraser/kidfm/releases)

## What a child gets

| | |
| --- | --- |
| **Four tracks** | Bass, chords, tune and drums, each a colour and a number on FX · SEL · ENV · LFO. Press to pick one, press again to switch it off. |
| **Loop what you play** | In an empty song, press REC, play, and press REC again on the beat: what was played is the loop, at the tempo it was played. After that REC records into the loop as it goes round. |
| **KEEP** | Nobody has to press REC first. Play something good, then hold SAVE, and the last loop's worth of notes becomes the loop. |
| **No wrong notes** | Every key is snapped to a scale a grown-up chooses (pentatonic by default). |
| **MAGIC** | GLO makes up a pattern that fits the track and the other parts. Hold it for a whole new song. |
| **STEPS** | A sixteen-step grid: black keys pick a drum or a note, white keys place it. |
| **JAM** | Eight wide pads across the keyboard: REPEAT, STUTTER, REVERSE, DIVE, RISE, ECHO, ROBOT, SQUEAK. Hold a key and the whole band goes through the effect. |
| **SONGS** | Four slots on the track buttons: press to play, hold to save, and a loop that is playing keeps playing while it is saved. Hold REC there for a new song, and once more to clear the saved one. Work in progress is kept by itself. |
| **Oops** | EDIT undoes the last thing, including a cleared track. |

And for the grown-up, behind **OCT− + OCT+ + HOME** held for three seconds: a volume ceiling, the scale and key, the loop length, MAGIC on or off, an auto stop, a swing for a bouncier groove, a dusty old-sampler sound, which of SLOOP's 27 effects sits on each JAM pad, and a switch to the full SLOOP.

<p>
<img src="assets/kidfm/tracks.png" width="160" alt="The tracks screen">
<img src="assets/kidfm/first-loop.png" width="160" alt="The first loop of an empty song: press REC again to loop what was played">
<img src="assets/kidfm/recording.png" width="160" alt="Recording a loop">
<img src="assets/kidfm/steps.png" width="160" alt="The STEPS grid on the drum track">
<img src="assets/kidfm/jam.png" width="160" alt="The JAM screen with RISE held">
<img src="assets/kidfm/keep.png" width="160" alt="Holding SAVE to keep what was just played">
<img src="assets/kidfm/clear-song.png" width="160" alt="Holding REC on the SONGS screen to clear a saved song">
<img src="assets/kidfm/grown-ups.png" width="160" alt="The grown-ups menu">
<img src="assets/kidfm/jam-pads.png" width="160" alt="The grown-ups menu scrolled to the JAM PAD lines">
</p>

The full manual is **[KIDFM.md](KIDFM.md)**, also on the [site](https://bgfraser.github.io/kidfm/manual/).

## Status

kidfm is a young project by one parent for their own children. Since 1.0 its versions are made by GitHub Actions from this repository, and each [release](https://github.com/bgfraser/kidfm/releases) says what it changed.

- It has been used on **two FM-1 units**, both with [m-bootloader](https://github.com/jvitkauskas/m-bootloader) 2.4. Nearly all of that use is on the first, an older unit with the Puya P25Q80 flash chip, where every version has run; versions 0.1 to 0.6 were installed there over SLOOP 2.8 through [M-Flasher](https://github.com/jvitkauskas/m-flasher).
- The second is a **newer unit with the UC25HQ80 flash chip**, which the SLOOP 2.8.5 code kidfm is built on supports. kidfm 1.1.0 was installed on it from the published installer page, first through m-bootloader's MIDI MODE over another custom firmware and then again over the running kidfm, in under a minute each time, and it started and answered the installer with its identity afterwards. That is one unit and a few installs, so it is far less tried than the older one.
- The **browser installer** is SLOOP's own installer carrying kidfm's package, its code unchanged. On the first FM-1, from Chrome on macOS, it installed kidfm 0.7 over the official V15 firmware, over SLOOP 2.8.5 and over kidfm 0.6 (that last one through m-bootloader's MIDI MODE), each in under a minute, and every version since over the one before. During the install over V15 the USB cable was pulled part-way through the write; the FM-1 came back in update mode and pressing Install again finished it. The USB connection dropped once during the install of 1.0 as well, and pressing Install again finished it. On that unit these runs used local copies of the page, before each version was published.
- **Leaving kidfm** was tried too: SLOOP 2.8.5 installed over it from [The Firmware Hub](https://thefirmwarehub.com/). The official V15 went on through m-bootloader's MIDI MODE; with kidfm running normally the install was refused, with nothing written (see *Going back and rescue*).
- None of this has been tried on an FM-1 with the stock bootloader. If you install kidfm on one, or on any unit where something goes differently, please [open an issue](https://github.com/bgfraser/kidfm/issues) to say how it went.
- The kid mode is checked on every build by a simulator (`tests/kid_sim.c`) that drives the real firmware UI and audio code on a computer. The same code, compiled for the browser, is the site's [PLAY page](https://bgfraser.github.io/kidfm/play/).

## Install

You need an FM-1, a USB **data** cable plugged straight into a computer (no hub), and **Chrome or Edge** on a desktop. Close other programs that use MIDI.

### From the browser

1. If your FM-1 has songs, samples or presets you care about, back them up first (see [Going back](#going-back-and-rescue)).
2. Open **<https://bgfraser.github.io/kidfm/install/>**.
3. Connect the FM-1, read and tick the acknowledgement, press **Install**, allow MIDI access, and wait for *Done*. Do not unplug the cable while it writes.

The page checks the package's SHA-256 before it offers to install it, and the update loader checks it again before starting it. Nothing is sent anywhere: the page only talks to the FM-1.

### With M-Flasher and m-bootloader

This is the route every kidfm version was installed by during development. On an FM-1 that has m-bootloader, hold **PLAY** while switching on to start its MIDI MODE, open M-Flasher's web tool in Chrome, let it save a backup, choose **Install firmware…** and pick the `.fwsc` from the [release](https://github.com/bgfraser/kidfm/releases). It writes the firmware area only (0x04000–0x92FFF) and leaves the bootloader, the settings and the stored songs alone.

### With Python

`python tools/fm1_install.py kidfm-X.Y.Z.fwsc` (the package of the release) is SLOOP's command-line installer (it needs `pip install mido python-rtmidi`). It speaks the same protocol as the browser installer but, unlike it, has not yet been tried with a kidfm package on a real unit.

### Going back and rescue

kidfm keeps SLOOP's storage formats, update loader and rescue paths, so the ways back are SLOOP's. What it can open is SLOOP's too: songs, presets and samples saved by SLOOP open in kidfm as they do in SLOOP 2.8.5, while those made under the official firmware or an unrelated custom firmware do not, and that firmware's data may be overwritten, so back up first.

- **To SLOOP:** install SLOOP from [its installer](https://isod89.github.io/sloop-fm1/). Songs made in kidfm are ordinary SLOOP 2.8.5 projects, and the settings, samples and presets stay.
- **To the official firmware:** use M-VAVE's own updater, M-UPGRADE, with the official FM-1 firmware from m-vave.com, as [SLOOP's README](README-SLOOP.md#going-back) describes. The official firmware cannot open SLOOP or kidfm songs. If your FM-1 has m-bootloader, start its MIDI MODE first (hold **PLAY** while switching on): running normally, kidfm, like SLOOP, refuses M-VAVE's update loader on such a unit and writes nothing, because that loader would overwrite the bootloader area. Through MIDI MODE the official V15 went onto the first test unit from The Firmware Hub's page.
- **An install was cut off:** the FM-1 stays in update mode; press Install again and it finishes.
- **kidfm no longer starts:** hold **OCT−** alone while switching on for *USB RESCUE*, then install again.
- **The FM-1 no longer starts at all:** recovery needs the chip's download mode ([M-Flasher](https://github.com/jvitkauskas/m-flasher)) or an [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).

For a child's unit it is worth saving a full flash backup with M-Flasher before the first install, so that there is always an exact copy to restore.

## Documentation

| | |
| --- | --- |
| [KIDFM.md](KIDFM.md) | The kidfm manual: every control, the screens, the grown-ups menu, what changed from SLOOP. |
| [DISCLAIMER.md](DISCLAIMER.md) | Risks, warranty, and what kidfm does and does not promise for children. |
| [CHANGELOG.md](CHANGELOG.md) | What each kidfm version up to 1.0 added; later versions carry their notes on the [releases](https://github.com/bgfraser/kidfm/releases) page. |
| [README-SLOOP.md](README-SLOOP.md), [GUIDE.md](GUIDE.md), [SLOOP.md](SLOOP.md) | SLOOP's own documentation, for the FULL SLOOP mode. |
| [BUILDING.md](BUILDING.md) | Building and testing the firmware (SLOOP's instructions), and how the checks and the releases run. |
| [LICENSING.md](LICENSING.md) | Licences of the code, the samples and the fonts. |

## Building and testing

The build is SLOOP's: see [BUILDING.md](BUILDING.md). `sh build.sh` produces `build/felucca.fwsc`. The kid mode's simulator needs only a C compiler once the build has generated its tables:

```
cc -O2 -w -Ibuild/gen -Ifirmware/src -Ifirmware/hal -o build/host/kid_sim tests/kid_sim.c -lm
build/host/kid_sim build/host        # checks, and screenshots as build/host/kid-*.ppm
```

`sh tests/run_tests.sh` runs SLOOP's whole host suite with the kid simulator in it, and `sh tests/quick_tests.sh` runs the kid simulator, plain and under the sanitizers, with the tests of the release tooling and of the web pages, in about a minute.

`python3 web/kidfm/make_site.py build/felucca.fwsc 1.2.0 /tmp/site` builds the site (the front page, the manual, the disclaimer, the installer and the PLAY page) around a package. The PLAY page is the firmware compiled for the browser by `python3 tools/build_emu.py` (Emscripten); [BUILDING.md](BUILDING.md#kidfm-in-the-browser) describes it. The published site is built that way by GitHub Actions from the package of the latest release, so it is not kept in this tree.

GitHub Actions builds the firmware and runs the quick tests on every pull request, runs the whole suite on every merge to `main`, and makes the releases. A pull request is merged as one commit that takes its title, which is written as a [Conventional Commits](https://www.conventionalcommits.org/) subject such as `feat(jam): a ninth pad` or `fix: the sweep stops at the top`; the next version number follows from those commits. [BUILDING.md](BUILDING.md#continuous-integration-and-releases) has the details.

The firmware image is within a kilobyte of the size of the FM-1's application slot, so a new feature of any size has to make room first.

## Credits

kidfm is a thin layer on other people's work, and nearly all of what you hear is theirs.

- **[SLOOP](https://github.com/isod89/sloop-fm1)** by isod89: the groovebox, its sequencer, effects, sounds, installer and tests. kidfm is a fork of SLOOP 2.8.5 and keeps its git history.
- **[Felucca](https://github.com/hugelton/Felucca)** by Leo Kuroshita (@kurogedelic), Hügelton Instruments: the firmware SLOOP is based on.
- **[M-Flasher](https://github.com/jvitkauskas/m-flasher)** and **[m-bootloader](https://github.com/jvitkauskas/m-bootloader)** by jvitkauskas: how kidfm was installed and backed up during development.
- The third-party code, samples and fonts listed in [LICENSING.md](LICENSING.md).

kidfm's own code (`firmware/src/kid.c`, the hooks marked `(kidfm)`, `firmware/host/emu.c`, `tests/kid_sim.c`, `web/kidfm/`) was written with an AI coding assistant, Claude Code, and checked on the simulator and on real FM-1 units. Please do not ask SLOOP's or Felucca's authors for help with kidfm; use this repository's [issues](https://github.com/bgfraser/kidfm/issues).

## Licence

Code: **GPL-3.0-only**, as SLOOP and Felucca (see [LICENSE](LICENSE), and [LICENSING.md](LICENSING.md) for the assets and third-party material). There is **no warranty**, to the extent the law allows.

M-VAVE and FM-1 are trademarks of their respective owners. kidfm is independent firmware that runs on FM-1 hardware and is not affiliated with, endorsed by or supported by M-VAVE, JieLi, Hügelton Instruments or the authors of SLOOP.
