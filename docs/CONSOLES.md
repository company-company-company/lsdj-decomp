# LSDj-style trackers on five consoles

This repository decompiles Little Sound Dj 9.4.2, a Game Boy program. This page
covers the related trackers in [Chiptunes.app](https://chiptunes.app) and the
cartridges attached to the releases here.

## What comes from where

| | Where it lives | Contains LSDj code? |
| --- | --- | --- |
| LSDj 9.4.2 decompilation | This repository | C and symbol maps that rebuild it. No ROM. |
| Trackers for five consoles | [trackers/](../trackers/README.md), and playable at Chiptunes.app | No. Written from scratch. |
| "Five Chips" cartridges | GitHub releases | No. Built by the Chiptunes.app exporters. |

The last column covers only the items listed, not everything on chiptunes.app.

The decompilation contributed knowledge: the save format, song structure, and
playback rules in [LSDJ_FORMAT_AND_AUDIO_SPEC.md](LSDJ_FORMAT_AND_AUDIO_SPEC.md).

## Channels

- **Game Boy:** two pulse, one wave, one noise.
- **NES:** two pulse, one triangle, one noise, one sampled (DPCM).
- **Genesis:** five FM voices, one sampled drum voice (the sixth FM channel in
  DAC mode), three square waves, one noise.
- **Commodore 64:** three voices with a shared filter. Drums take turns with
  the chord and bass voices.
- **Master System:** three square waves and one noise. The noise channel can
  follow the third square wave for a metallic bass. YM2413 FM is optional.

## Moving a song to another console

In the tracker, press **Adapt** and pick the target console. The converter:

1. reads the song and identifies the lead, harmony, bass, and drum parts;
2. assigns each part to channels the target chip has;
3. rebuilds the song with instruments native to that chip.

Any of the five can be converted to any other. Each conversion is a new
arrangement, so converting there and back does not restore the original.
Save the song as JSON first if you want to keep it.

The Remix Mode keys in the Chiptunes.app studio do a related job for the song that
is playing. There can be a short gap at the switch.

## The Five Chips cartridges

These play one song each. They are not on-console trackers: composing happens
in the browser.

| File | Load it with | Controls |
| --- | --- | --- |
| `five-chips-gameboy.gb` | Game Boy emulator or flash cart | A or Start: play/pause. B: track list. |
| `five-chips-gameboy.pocket` | Analogue Pocket | Same as above |
| `five-chips-nes.nes` | NES emulator or flash cart | Start: play/stop. Up/Down: choose channel. A: mute. B: duty. Left/Right: key. Select: restart. |
| `five-chips-genesis.bin` | Genesis / Mega Drive emulator or flash cart | A: play/pause. Start: restart. Up/Down: choose channel. B: mute. Left/Right: FM brightness. |
| `five-chips-c64.prg` | C64 or emulator, joystick in port 2 | Fire: play/pause. Left/Right: filter cutoff. Up/Down: resonance. |
| `five-chips-mastersystem.sms` | Master System emulator or flash cart | Button 1: play/pause. Button 2: mute. Up/Down: choose channel. Left/Right: key. |

The C64 screen also lists `1/2/3` for mute and `F` for the filter mode. Those
labels do not match the keys the program reads, so use the joystick.

Chiptunes.app exports Genesis cartridges as `.md`. The release file is named `.bin`,
and the format is the same.

The `.nsf`, `.sid`, and `.vgm` files are the same song for music players.

### What was tested

Automated checks ran the machine code in each NES, Genesis, C64, and Master
System cartridge, then checked the start-up screen, the sound chip writes, and
the pause control. The Game Boy files were run on an emulated CPU and sound
chip and produced audio. None of these files have been tested on original
hardware yet.
