# kidfm

kidfm is a firmware for the M-VAVE FM-1 made for children. It is a fork of [SLOOP](https://github.com/isod89/sloop-fm1) 2.8.5 (itself based on [Felucca](https://github.com/hugelton/Felucca)), and it keeps all of SLOOP inside: the FM-1 simply powers on in a *kid mode* where every button does one obvious thing, every key sounds right, and the deeper machine is out of reach until a grown-up asks for it with a three-button combination.

Licence: GPL-3.0-only, as SLOOP and Felucca. No warranty; custom firmware is installed at your own risk (see `DISCLAIMER.md`).

## What a child sees

The screen shows four tracks, each a colour and a number: **1 bass**, **2 chords**, **3 tune** and **4 drums**. The row of squares under each name is the loop that track plays. The keys always play the track that is picked, and they are locked to a scale, so there are no wrong notes.

| Control | What it does |
| --- | --- |
| **FX · SEL · ENV · LFO** | Tracks 1 to 4. Press one to pick it; press it again to turn it off or back on. |
| **PLAY** | Start and stop. |
| **REC** | Record what you play into the loop. If nothing is playing, the first note you play starts the loop. Press again to stop recording. In an empty song it makes the first loop (below). **Hold** it to clear the track. |
| **EDIT** | Oops: undo the last thing (press again to bring it back). |
| **GLO** | **MAGIC**: makes up a pattern for the track picked. **Hold** it for a whole new song. |
| **SEQ** | The STEPS screen (below). |
| **SAVE** | The SONGS screen (below). **Hold** it to KEEP what you just played (below). |
| **ARP** | The JAM screen (below). **Hold** it for ripple: the notes you hold play one after another. |
| **HOME** | Back to the tracks. On the tracks screen it silences every note. |
| **OCT− · OCT+** | One octave down or up. |
| **SELECT** knob | Tempo (60 to 180). |
| **ALGORITHM** knob | The family of sounds: bass, keys, bells, lead, strum, soft, fun. On the drum track it jumps five kits. |
| **PRESETS** knob | The next sound in the family (eight each), or the next drum kit. |
| **KNOB 1 to 4** | Loud, tone, echo, space for the track picked. |
| **MASTER** | Volume, up to the limit a grown-up has set. |

Holding a button that also has a "hold" action shows a bar filling up; letting go before it is full does the ordinary press instead, so nothing is cleared or overwritten by accident.

### The first loop

An empty song has no loop yet, so the first thing recorded decides how long the loop is and how fast it goes. Press **REC**, then play. Nothing loops and there is no beat to keep to; the REC light stays on and the screen says REC AGAIN TO LOOP IT. Press **REC** again on the beat where the phrase should come round, and what was played is the loop, already playing from the top.

kidfm takes the loop to be one, two or four bars, whichever comes nearest the tempo on the screen, and sets the tempo to fit, so a phrase played faster or slower than the number showing still loops in time; one played close to that tempo leaves it alone. The notes are put on the nearest step. **PLAY** in place of the second REC throws the take away, and a take left running closes by itself after 24 seconds. A loop made this way can be slower than 60 or faster than 180, the ends of what SELECT reaches; turning SELECT brings the tempo back inside them.

This is SLOOP's free take. Once any track has notes, REC records at the song's tempo, as in the table above.

### STEPS

SEQ opens a grid of the bar: sixteen steps across, eleven rows up. A **black key** picks a row and plays it, so you hear what you are about to place: on the drum track the rows are kick, snare, clap, hat, open hat, rim, two toms, crash, shaker and cowbell, and on the other tracks they are eleven notes of the scale. A **white key** puts the row's sound on that step, or takes it off again, and the lit white keys always show the row's pattern. OCT− and OCT+ move between bars when the loop is longer than one. EDIT undoes everything placed since the screen was opened.

### SONGS

SAVE opens four song slots on the track buttons. Press a slot to play that song (while playing it switches in time, on the next bar); **hold** a slot to save into it. The music plays on while a song is saved. The song can be played from its slot at once, and it is written to the FM-1's lasting memory the next time the music stops, a few seconds after it has gone quiet. So stop the music before switching the FM-1 off: a song saved while the music played, and switched off still playing, is lost.

Holding **REC** on this screen starts an empty song and leaves the saved songs as they are. Holding REC again while the song is still empty clears the save of the song that is lit (the bar then says CLEAR SAVED SONG, and the screen SONG 2 CLEARED); EDIT does not bring a cleared save back. Two holds are needed so that starting a new song after saving one never costs the save.

The song in progress is also kept by itself whenever the FM-1 is stopped and quiet, and kidfm stops by itself after five minutes without a touch so that this happens even when a child walks away with the loop running.

### KEEP

Nobody has to press REC before playing something good. kidfm quietly remembers the notes played on the keys while REC is off, and holding **SAVE** on the tracks screen until the KEEP IT bar is full puts the last loop's worth of them into the loop, on the track they were played on, exactly as if REC had been on. SAVE glows faintly while there is something to keep.

If the loop is playing, the notes land on the steps where they were heard, on top of whatever that track already plays. If nothing is playing, the first note becomes the start of the loop, the rest follow at the tempo on the screen, and the loop starts playing straight away; when there was a pause of a bar or more, only what came after the pause is kept, so a few stray notes from earlier do not come along. EDIT takes a KEEP back like anything else, and holding REC still clears the track for a fresh start.

What is remembered is the most recent 64 notes, and it is forgotten after half a minute without a note, when PLAY starts or stops the music, and once it has been kept. Notes that REC recorded are already in the loop, so they are not remembered a second time. The JAM pads and the STEPS screen are not notes, and are not remembered either.

### JAM

ARP opens JAM, for playing with a loop once it is going. The keys stop being notes and become eight wide pads, left to right across the keyboard as the screen shows them: REPEAT, STUTTER, REVERSE, DIVE, RISE, ECHO, ROBOT and SQUEAK. DIVE and RISE are the two filter sweeps, one sinking into a dark muffle and the other thinning out upwards. Held down, each takes four beats of the tempo to get all the way there and then stays, so a slower song gets a slower sweep (in FULL SLOOP the same two effects keep SLOOP's own quick sweep of about a third of a second). Hold any key of a pad and the whole band goes through that effect, in time with the music; let go and the music comes back exactly where it would have been. Every other pad glows on the keys so the eight can be told apart, and the one held lights up.

On this screen the four track buttons switch the players off and on with a single press, and **KNOB 1** is WHOOSH, a filter over everything: left makes it dark and muffled, right thin and bright. SELECT is still the tempo. Nothing in JAM changes the song: REC, MAGIC and the sound knobs do nothing here, and the WHOOSH is taken off again when you leave. HOME or ARP goes back to the tracks.

A grown-up can put any of SLOOP's 27 punch-in effects on any pad, with the JAM PAD lines of the menu below. The screen shows them under short names of kidfm's own; this is which is which, with the eight a new unit starts with in bold:

| On the pad | SLOOP's name | | On the pad | SLOOP's name | | On the pad | SLOOP's name |
| --- | --- | --- | --- | --- | --- | --- | --- |
| AGAIN | LOOP 4 | | **RISE** | HIGH | | NO HIGH | KILL HIGH |
| **REPEAT** | LOOP 8 | | PHONE | PHONE | | REWIND | REWIND |
| **STUTTER** | LOOP 16 | | **ROBOT** | CRUSH | | **SQUEAK** | OCT UP |
| BUZZ | LOOP 32 | | CRUNCH | ALIAS | | JET | FLANGER |
| JITTER | STUTTER | | CHOP | GATE | | SPIN | AUTO-PAN |
| **REVERSE** | REVERSE | | **ECHO** | ECHO | | FREEZE | FREEZE |
| STOP | STOP | | WOBBLE | WOBBLE | | GALLOP | LOOP 8T |
| SLOW | HALF | | NO BASS | KILL LOW | | MONO | MONO |
| **DIVE** | LOW | | NO MID | KILL MID | | FADE | FADE OUT |

In FULL SLOOP the whole set is on the keys as ever, with FX held.

### MAGIC

MAGIC writes a pattern that suits the track: a drum beat with an occasional fill, a bass line, chords, or a tune. The three melodic tracks follow the same chords: if the bass or the chords are already there, the new part listens to them, otherwise a progression is picked at random. Everything stays in the key and scale chosen in the grown-up menu, and EDIT undoes it. It can be turned off for children who should make every note themselves.

## For grown-ups

Hold **OCT− + OCT+ + HOME** together for three seconds (a countdown shows). SELECT moves between the lines (there are more than fit, so the list scrolls), KNOB 1 changes the value, HOME leaves. The same combination works from the full SLOOP, where the three buttons do nothing else while they are held, and SLOOP's own MENU (HOME held) also has a last section, KIDFM, whose GROWN-UPS MENU row opens it with OCT+.

| Setting | Values | Notes |
| --- | --- | --- |
| MODE | KID · FULL SLOOP | What the FM-1 runs now and powers on in. FULL SLOOP is the complete groovebox, as documented in `README-SLOOP.md`, `GUIDE.md` and `SLOOP.md`. |
| MAX VOLUME | 70% · 50% · 35% · 100% | A ceiling applied after the limiter, so MASTER fully up is never louder than this. It holds in SLOOP too. |
| NOTES | EASY · EASY MINOR · MAJOR · MINOR · ALL | The scale every key is snapped to: pentatonic, minor pentatonic, major, minor, or no lock. |
| KEY | C to B | The root of that scale and of what MAGIC writes. |
| LOOP | 2 BARS · 4 BARS · 1 BAR | The length of MAGIC's patterns, and of the loop KEEP makes, in an empty song. A first loop recorded with REC is as long as it was played. |
| MAGIC | ON · OFF | |
| AUTO STOP | 5 MIN · 15 MIN · OFF | |
| CLICK | OFF · ON | A metronome while recording. |
| SWING | OFF · LIGHT · MEDIUM · HEAVY | Plays every second sixteenth note a little late, for a bouncier groove: lightly, more, or as far as a triplet feel. It holds for every song while the kid mode runs. |
| DUST | OFF · LIGHT · MEDIUM · HEAVY | Plays everything through an old sampler and a worn record: a little grit, a duller top and some crackle while the loop runs. Like SWING, it holds for every song while the kid mode runs. |
| JAM PAD 1 to 8 | any of the 27 effects | The effect on each pad of the JAM screen, left to right. KNOB 1 steps through all 27 in a ring, starting from the pad's own. |
| UPDATE MODE | press REC | Restarts into the chip's update mode (what OCT− + OCT+ held for five seconds does in SLOOP). In kid mode that two-button combination does nothing. |

The settings are stored with SLOOP's own settings and survive power-off. A song made in kid mode is an ordinary SLOOP project: switch MODE to FULL SLOOP to edit it in depth, and back again to hand it over.

What stays as in SLOOP, because the rescue paths live there: holding **OCT−** alone while switching on opens USB RESCUE, holding **OCT− + OCT+** while switching on starts the button calibration, the web editor and the installers find the FM-1 as before (its USB name is unchanged), and updates over USB work in either mode. kidfm answers with a package identity of its own, `FM-1_54336`, where SLOOP answers `FM-1_900`, so that an installer or a firmware directory can tell the two apart; nothing else depends on it.

## Building and installing

See `BUILDING.md`. `sh build.sh` produces `build/felucca.fwsc`, a package in SLOOP's format with kidfm's own identity (`FM-1_54336`), which SLOOP's own installers take: the browser installer on kidfm's site is SLOOP's page with this package in it, and `tools/fm1_install.py` is the same thing on the command line. On an FM-1 that has m-bootloader there is a second route, M-Flasher's web tool: start the FM-1 in m-bootloader's MIDI MODE (hold PLAY while switching on), open the tool in Chrome, save a backup, then choose **Install firmware…** and this package. Either way only the firmware area (0x04000–0x92FFF) is written and the bootloader, the settings and the stored songs are left alone, so going back is a matter of installing SLOOP's package the same way or restoring the backup. Going from kidfm to the official firmware on a unit with m-bootloader has to start from m-bootloader's MIDI MODE, because SLOOP's update code, which kidfm keeps, refuses M-VAVE's loader where it would overwrite the bootloader area. What has been tried on real hardware is listed in `README.md` and `DISCLAIMER.md`. The image is close to the size of the application slot (about 0.4 KB free), which is why the boot logo is text and why new features have to be paid for.

`tests/kid_sim.c` runs the kid mode on a computer, on the same harness as SLOOP's UI tests: it checks the panel, STEPS, SONGS, four hundred MAGIC songs in every key and scale, the grown-up menu and the volume ceiling, then thirty thousand frames of random button mashing, and writes screenshots of every screen to `build/host/kid-*.ppm`. `tests/run_tests.sh` runs it with the rest of SLOOP's suite.

## How kidfm sits on SLOOP 2.8.5

The kid mode is one new file, `firmware/src/kid.c`, compiled in by `FELUCCA_KID` (on in the firmware, off in SLOOP's own host tests, which therefore run unchanged). The hooks into SLOOP are small and marked `(kidfm)`: `ui_input.c` and `ui_draw.c` hand the panel and the screen to it, `ui_layers.c` hides the buttons from the audio interrupt while it runs, `seq.c` plays the note a STEPS row is given, gives JAM's pads their effects and notes down what is played for KEEP (beside SLOOP's free take, whose way of laying notes onto steps it follows), `punch.c` times the two filter sweeps to four beats while JAM is up, `fx.c` applies MAX VOLUME, `ui.c` and `project.c` keep its settings in the settings' side record, `main.c` starts it and guards the update combination, and `splash.c` and the ABOUT page carry the name. The boot loader, the rescue, the storage formats and the audio engines are untouched. Outside the firmware, kidfm has its own front page (`README.md`, with SLOOP's kept as `README-SLOOP.md`), its disclaimer and changelog, and its site in `docs/`, built by `web/kidfm/make_site.py`: the installer there is SLOOP's (`web/index_pkg.html`, `web/fm1ota.js`, `web/fm1pkg.js`) with kidfm's texts around its unchanged update logic, in place of SLOOP's built site and web editor, which are not published from this repository, and a PLAY page that runs the kid mode in the browser (`firmware/host/emu.c`, the firmware on the tests' harness, compiled to WebAssembly; see `BUILDING.md`).

kidfm stays on SLOOP 2.8.5 on purpose. Its author's work has moved to SLOOP 3 (`isod89/sloop3-fm1`), a rewrite from scratch that was still a public beta at the end of 2026, with its own toolchain, installer and package format and next to no room left in its firmware area; 2.8.5 has had no release since November 2026 but is the stable one. The kid mode's design (screens, gestures, the generator) does not depend on SLOOP 2's internals and can be carried over once SLOOP 3 is stable.
