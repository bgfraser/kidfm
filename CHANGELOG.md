# Changelog

kidfm's versions up to 1.0. Each is SLOOP 2.8.5 with the kid mode on top; SLOOP's own history is in `README-SLOOP.md` and in the git log.

After 1.0 the versions are numbered X.Y.Z and each [release](https://github.com/bgfraser/kidfm/releases) carries its own notes, made from the commits since the one before (see *Continuous integration and releases* in `BUILDING.md`).

## 1.0 (2026-12-31)

- The firmware of 0.7 under a full version number: the two packages differ only in the version shown on the start screen. Installed over 0.7 on the test FM-1 with the browser installer.
- The manual describes kidfm as it is, without the notes on which version brought what; that history is in this file.
- The site's front page: a paragraph in *Installing* that had come out doubled in 0.7 is put right.

## 0.7 (2026-12-31)

- kidfm has a package identity of its own, `FM-1_54336`, in place of SLOOP's `FM-1_900`, so installers and firmware directories can tell which of the two is on an FM-1. The number is K-I-D-F-M on a phone keypad, and long on purpose: every three-digit `FM-1_9NN` number falls in some other firmware's range on The Firmware Hub. Nothing changes in how it plays, saves or updates.
- `build.sh --release X.Y` names the package `kidfm-X.Y.fwsc` and sets the version string, leaving the identity alone.
- Tried on one FM-1 (older flash chip, m-bootloader 2.4) with the browser installer: installed over the official V15, over SLOOP 2.8.5 and over kidfm 0.6, an install resumed after the cable was pulled, and SLOOP installed over it again.
- The repository: an `fmhub.json` describing kidfm for The Firmware Hub, and SLOOP's hip-hop sample pack for its web editor, which kidfm does not ship, is left out.

## 0.6 (2026-12-31)

The first public release.

- JAM: the two filter sweeps, DIVE and RISE, take four beats of the tempo to get all the way and then stay, so a slower song gets a slower sweep. In FULL SLOOP the same effects keep SLOOP's own quick sweep.

## 0.5

- JAM: DIVE and RISE (SLOOP's low-pass and high-pass sweeps) take the place of REWIND and STOP on the fourth and fifth pads.
- Grown-ups menu: JAM PAD 1 to 8 put any of SLOOP's 27 punch-in effects on any pad. The menu scrolls. Settings saved by earlier versions are kept.
- Every effect has a short name of kidfm's own on the pads; the manual lists which is which.

## 0.4

- KEEP: the notes played while REC is off are remembered for half a minute, and holding SAVE on the tracks screen puts the last loop's worth of them into the loop, as if REC had been on. Stopped, the first note becomes the start of the loop and the loop plays.
- SAVE glows while there is something to keep; a tap of SAVE opens SONGS when the button is let go.

## 0.3

- JAM: ARP opens a screen where the keys are eight wide effect pads over the whole band, the track buttons switch the players off and on at once, and KNOB 1 is WHOOSH, a filter over everything.
- Ripple (the arpeggiator) moved to holding ARP.

## 0.2

- The grown-ups menu can be reached from the full SLOOP: the three-button hold works there too, and SLOOP's MENU has a KIDFM section.

## 0.1

- The kid mode: four tracks on FX · SEL · ENV · LFO, one-press recording, keys locked to a scale, undo on EDIT, MAGIC patterns and songs, the STEPS grid, four SONGS slots, autosave and auto stop.
- The grown-ups menu behind OCT− + OCT+ + HOME: mode, a volume ceiling, scale and key, loop length, MAGIC, auto stop, click, update mode.
