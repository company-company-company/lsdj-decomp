# Console trackers

The source of the five trackers in [Chiptunes.app](https://chiptunes.app): Game
Boy, NES, Genesis, Commodore 64, and Master System. They use the Song, Chain,
Phrase, Instrument, Table, and Groove screens that LSDj made familiar. They are
new programs and contain no LSDj code. The Game Boy one is also new; it is not
the decompiled LSDj in the rest of this repository.

Copied from Chiptunes.app commit `a5a10d8`. The website is developed separately,
so it can be ahead of this copy.

## Run it

You need Node 22.12 or newer.

```sh
cd trackers
npm install
npm start          # http://127.0.0.1:4600
```

You can write songs, adapt them to another console, save and load them as JSON,
and export cartridges and music files. **This page does not play sound.**
Chiptunes.app plays songs through its own emulators, which are not included.
Export the song and open it in an emulator, or use the website.

```sh
npm test           # adapt all 20 console pairs, boot the four non-Game Boy cartridges
npm run export     # write one song for all five consoles to out/
```

## Files

| Path | What it does |
| --- | --- |
| `src/chips/tracker-core.js` | Song format, console definitions, and finding the lead, harmony, bass, and drums |
| `src/chips/lsdj-{gb,nes,genesis,sid,sms}.js` | One console each: instruments, arranging, and cartridge export |
| `src/chips/frame-adapt.js` | Converts recorded sound chip writes between consoles |
| `src/chips/native-tracker-hub.js` | The functions to import: create, adapt, compile |
| `src/chips/asm-cpu.js`, `rom-font.js` | Small 6502, Z80, and 68000 assemblers, and the screen font |
| `src/lsdj-rom.js`, `nes-rom.js`, `gen-rom.js` | Cartridge builders. `lsdj-rom.js` builds a Game Boy player cartridge; it is not an LSDj ROM. |
| `src/nes-jukebox.s` | Source of the NES player embedded in `nes-rom.js`. Rebuild it with `scripts/build-nes-jukebox.sh`, which needs cc65. |
| `web/native-tracker-ui.ts` | The tracker interface |

## Use it in code

```js
import { createNativeSong, adaptChipSong, compileNativeSong } from "./src/chips/native-tracker-hub.js";

const song = createNativeSong("gb");          // gb, nes, gen, sid or sms
const genesis = adaptChipSong(song, "gen");   // a new arrangement; the original is unchanged
const { primary, ext } = compileNativeSong(genesis);
```

## Known limits

- The C64 cartridge screen lists keys that do not match what the program reads.
  Use the joystick. See [../docs/CONSOLES.md](../docs/CONSOLES.md).
- The cartridges are checked in emulation, not on original hardware.

MIT licensed. See [LICENSE](LICENSE).
