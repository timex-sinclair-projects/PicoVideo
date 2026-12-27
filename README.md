# PicoVideo

<img src="docs/picovideo-board.svg" alt="Illustration of the PicoVideo v3.1 board: a Raspberry Pi Pico, a GAL in a socket, three bus buffers, a VGA connector, an audio jack and the TS2068 edge connector">

PicoVideo is an expansion board for the Timex/Sinclair TS2068 that uses a
Raspberry Pi Pico to generate VGA video. It gives a clearer picture than the
stock video output and adds new video modes: four-color, 64 columns with
individual attributes, and 80 columns with a font you can load.

The manual and the ULAplus color guide are on the
[docs site](https://timex-sinclair-projects.github.io/PicoVideo/).

> **Still in development. Use at your own risk.**

## Which firmware should I use?

| Version | Status | Get it |
|---|---|---|
| **V4** | Stable. Shipped on earlier boards; new boards ship with 4.6. Fixes stray "rogue" pixels on boards with the faster Atmel PLDs. | [`V4/picoTsVid.uf2`](V4/picoTsVid.uf2) |
| **4.7** | Stable. Everything in 4.6, plus [mode 9](docs/mode9.md): 512 × 192 in 256 colours, in two pages. [Tested on one board](#what-was-tested-in-47). | [Releases](https://github.com/timex-sinclair-projects/PicoVideo/releases/tag/v4.7) |
| **4.6** | Stable. Adds Speccy Black, DF2 writes through DF1, video modes 3, 5 and 7 ([features](docs/features.md)), [TS-2068 Megabank](https://github.com/timex-sinclair-projects/TS-2068-Megabank) support and a photo palette, where each normal color is a darker version of its BRIGHT color ([details](docs/photo-palette.md)). [Tested on one board](#what-was-tested-in-46). | [Releases](https://github.com/timex-sinclair-projects/PicoVideo/releases/tag/v4.6) |

Older builds (V2.0, V3.0 RC1, 4.2, 4.5) are on the [Releases page](https://github.com/timex-sinclair-projects/PicoVideo/releases) too.

To flash the board, follow [V4/readme.md](V4/readme.md). In short: remove the
board, hold **BOOTSEL** on the Pico while you plug in USB, then drag the
`.uf2` file onto the `RPI-RP2` drive that appears.

### What was tested in 4.7

On one board, 10 Dec 2026, with a build of the 4.7 change. The released
`picoTsVid-v4.7.uf2` differs from that build only in its version number.

- [`mode9test.tap`](firmware/tests/2068/mode9test.tap): every register check
  passed, both mode 9 pages drew correctly, and the pages swapped cleanly.
- The [board test](docs/mode9.md#everything-at-once),
  `examples/demo/picovideo-test.tap`: all fifteen read-back checks passed. It
  runs every scene of the 4.6 demo too, so it covers the other modes after the
  screen copy shrank to 16 KB.

Not tested on a board: the released 4.7 image itself, other boards, and the
original palette.

### What was tested in 4.6

On one board, 22 Nov 2026:

- A build of the 4.6 change read every register back correctly, passed a
  demo's 12 feature self-tests and ran a program that draws to the screen
  quickly. The released `picoTsVid-v4.6.uf2` differs from that build only in
  its version number.
- On the released 4.5, the manual's 10
  [example programs](docs/manual/examples/) all worked, and border stripes
  showed during a tape SAVE. (With a TS-Pico fitted, use `SAVE "tpi:tape"`
  first: a save to the SD card makes no stripes.) 4.5 read registers
  `$46`–`$48` wrongly on that board, which is what 4.6 fixes.

Not tested on a board: the released 4.6 image itself, mode 1 (second display file), port `$F4` and Megabank
paging, other boards, non-default builds (including the original palette and
Debug), and compatibility with a range of existing software. Please
[report problems](https://github.com/timex-sinclair-projects/PicoVideo/issues).

## What's in this repository

| Folder | Contents |
|---|---|
| [`firmware/`](firmware/) | Pico C source (Pico SDK, CMake). Core 0 handles the TS2068 bus and core 1 generates VGA. |
| [`pld/`](pld/) | WinCUPL source and JEDEC file for the GAL16V8/ATF16V8 bus-decode PLD. |
| [`hardware/`](hardware/) | Current SMD board in EasyEDA Pro (schematic, PCB, BOM), plus the earlier Altium design and its Gerbers. 3D-printable cases for both boards. |
| [`docs/`](docs/) | Programmer's reference for the 4.2 features. Published as the [docs site](https://timex-sinclair-projects.github.io/PicoVideo/). |
| [`examples/`](examples/) | 80-column text routines for the TS2068 (z88dk C and Z80 assembler). |
| [`V4/`](V4/) | The V4 firmware image and flashing guide, kept at this path so existing links keep working. |
| [`docs/manual/`](docs/manual/) | User and programmer's manual for 4.6: [read it online](https://timex-sinclair-projects.github.io/PicoVideo/manual/PicoVideo%20Manual.html), or print the PDF or booklet PDF. |
| [`docs/ulaplus-color-guide.html`](docs/ulaplus-color-guide.html) | [ULAplus color guide](https://timex-sinclair-projects.github.io/PicoVideo/ulaplus-color-guide.html): how a color byte is built, a chart of all 256 colors, and a palette builder that writes the BASIC to load it. |
| [`PicoVideo manual.pdf`](PicoVideo%20manual.pdf) | Earlier user manual, for V4. |

## History

Earlier, each release was uploaded as a zip in its own folder. Those zips are
now unpacked, and the git history replays them in order:
V2.0 → V3.0 RC1 → V4 → 4.2. Run `git log -p -- firmware/` to see exactly what
changed between releases. The original zips are still in the history:
`git log --diff-filter=D --name-only -- "*.zip"`.

## Credits

Hardware, PLD and firmware by J. Burrell ([@jburrell7](https://github.com/jburrell7)).
3D-printable cases by Joe VandeZande.
Published by Timex Sinclair Projects under the [MIT License](LICENSE).
