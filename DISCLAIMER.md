# Disclaimer

Please read this before installing kidfm. It is short, and it matters more than usual because the device is likely to end up in a child's hands.

## Unofficial firmware

kidfm is independent, unofficial firmware for the M-VAVE FM-1. It is not made, endorsed, tested or supported by M-VAVE, by JieLi (who make the chip), by Hügelton Instruments (Felucca), or by the author of SLOOP. "M-VAVE" and "FM-1" are trademarks of their respective owners and are used here only to say which hardware the firmware runs on.

kidfm is a fork of SLOOP 2.8.5. If something goes wrong with kidfm, it is kidfm's problem: please report it in [this repository's issues](https://github.com/bgfraser/kidfm/issues) and do not ask SLOOP's or Felucca's authors for support.

## No warranty

kidfm is free software under the GNU General Public License, version 3. As sections 15 and 16 of that licence say, it is provided **"as is", without warranty of any kind**, express or implied, including any warranty of merchantability or fitness for a particular purpose, and its authors and contributors are **not liable for any damage** that comes from using it or from being unable to use it. That includes a device that no longer works, lost songs and settings, and anything connected to the device.

## Installing custom firmware is at your own risk

- **It can leave an FM-1 unable to start.** An install that is interrupted, a package that does not suit a hardware revision, a faulty cable or a bug can all do this. kidfm keeps SLOOP's rescue paths (the update mode resumes an interrupted install; holding OCT− at power-on opens USB RESCUE), but if those fail, recovery needs the chip's USB download mode and a tool such as [M-Flasher](https://github.com/jvitkauskas/m-flasher), or dedicated hardware such as an [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter). You may not be able to recover it.
- **It may affect your warranty** and your right to return the unit. Check with the seller before you install anything if that matters to you.
- **Back up first.** Songs, samples and presets made under the official firmware cannot be read by kidfm, and the official firmware cannot read kidfm's. A full flash backup taken with M-Flasher before the first install is the only exact way back.
- **Only install on an FM-1.** The installer refuses other devices it recognises, but nothing can make that check perfect.

## What has and has not been tested

kidfm is a small project with one maintainer and two test devices.

- Every version has run on **one FM-1 with the older Puya P25Q80 flash chip** and m-bootloader 2.4. Versions up to 0.6 were installed there over SLOOP 2.8 with M-Flasher.
- On **one newer FM-1 with the UC25HQ80 flash chip** (kidfm inherits SLOOP 2.8.5's support for it) and m-bootloader 2.4, kidfm 1.1.0 was installed twice from the published installer page, once through m-bootloader's MIDI MODE and once over the running kidfm, and started afterwards. It has had far less use there than on the older unit.
- It has **not** been tried on the Fame MiniFM or on any other hardware.
- The browser installer is SLOOP's installer with kidfm's package in it. On that same FM-1, from Chrome on macOS, it installed kidfm 0.7 over the official V15 firmware, over SLOOP 2.8.5 and over kidfm 0.6, and each later version over the one before, and twice finished an install after the USB connection had been cut part-way through. It has not been tried on an FM-1 with the stock bootloader.
- Much of kidfm's own code was written with an AI coding assistant and reviewed and tested by a person on a simulator and on the device. It has not had the years of use that the official firmware or SLOOP have had.

Expect bugs. A bug can lose a song.

## Children

kidfm changes what the buttons, keys and screen of an FM-1 do. It does not change the hardware, and it makes no claim about the safety of that hardware for children.

- **The FM-1 is not a toy.** It is an electronic musical instrument sold for general use. This project has not assessed it against any toy-safety standard and knows of no such assessment, and it may have parts small enough to be a hazard for very young children. Decide for yourself whether it suits your child's age, and supervise young children.
- **MAX VOLUME is not hearing protection.** The grown-ups menu can cap the level the firmware sends to the FM-1's output. That is a convenience, not a certified limiter: how loud it actually is depends on the headphones or speakers, on anything plugged in between, and on recordings played through other paths. Children's hearing is damaged more easily than adults'. Choose volume-limited headphones made for children, check the level with your own ears first, and keep sessions short.
- **The grown-up lock is a deterrent, not a barrier.** A three-button hold keeps small hands out of the settings by accident. A curious child can learn it.
- **Use a safe power source.** The FM-1 is powered over USB; use a good cable and a reputable charger or computer port, as you would with any device a child handles.

## Sounds, names and data

The sounds and effects are SLOOP's and Felucca's; their licences are in [LICENSING.md](LICENSING.md). Drum-kit and sound names describe styles and are not products.

kidfm collects nothing. The firmware has no network connection and never enables the chip's radio, and the installer page talks only to the FM-1 over USB; it sends no data about you or your device anywhere.

## Going back

You can return to SLOOP or to the official firmware at any time; see [Going back and rescue](README.md#going-back-and-rescue).
