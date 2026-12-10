# Mode 9: 512 × 192 in 256 colours, two pages

> **New in firmware 4.7.** A build of it passed its board tests on one
> PicoVideo board on 10 December 2026, as well as the host tests and
> `check_arm.py`.

Mode 9 has 512 × 192 pixels, a byte a pixel, in two pages of 96 KB each. A
program can draw one page while the other is shown. It works the same way as
mode 9 on the
[PicoVideo HDMI](https://github.com/timex-sinclair-projects/PicoVideoHDMI)
card, except for the memory window (see below).

| What | How |
| --- | --- |
| Turn it on | Register `$41` = 9 while `$40` is non-zero: `OUT 48955,65: OUT 65339,9`, then `OUT 48955,64: OUT 65339,1`. Set `$41` = 0 to go back. |
| Pixels | GGGRRRBB, the same colour byte as ULAplus and quad colour. Line *y* starts at *y* × 512, top line first. |
| Page shown | Register `$50`: bit 0 picks page 0 or 1. A change shows from the next whole frame, so the picture doesn't tear. |
| Page written | Register `$51`: bit 0 picks the page that port `$E0` writes. |
| Writing pixels | Set the address with `OUT $E1` (bits 0–7), `OUT $E2` (bits 8–15) and `OUT $E3` (bits 16–17). Then each `OUT $E0` writes a byte there and moves the address on. An address past the end of the page wraps to its start. With `OTIR`, a full page takes about 0.6 s. |
| Border | The normal `BORDER` colour all round, even though `$40` has turned the palette on. |
| Reading back | `$50` and `$51` read back through port `$FF3B` as they were written. |

`OUT $E0` writes in any mode, so a program can fill a page before it turns
mode 9 on.

**The 2068 sees `$E0` and `$E2` too.** They are even ports, so the TS2068
also takes them as port `$FE` (see the manual's section on development ports).
Each pixel byte sent to `$E0` also sets the 2068's own border (bits 0–2), MIC
(bit 3) and speaker (bit 4). PicoVideo's picture is unaffected: its border comes
from writes to `$FE` itself. But filling a page makes the 2068's speaker buzz,
and puts noise on the tape output. Send an `OUT $FE` afterwards to put the
border back on the 2068's own video output.

Both pages start black at power-on.

## Differences from the HDMI card

- **No memory window.** On the HDMI card, registers `$52` and `$53` also copy
  memory writes in a chosen 16 KB block into the page. PicoVideo's GAL only
  passes on memory writes to `4000h`–`7FFFh`, so this needs a change to the PLD
  first. Here `$52` and `$53` read back as `$FF`, like any other unused
  register, so a program can tell the window isn't there.
- **No gamma or normal-colour registers** (`$54`, `$55`). PicoVideo's VGA
  output has only 3 bits of red and green and 2 of blue, so there are no levels
  in between to choose from.

## Changes made for mode 9

- **Ports `$E0`–`$E3`.** Before this change, mode 9 was reserved and unfinished.
  Port `$E0` stored bytes in the 48 KB screen copy, and only while mode 9 was on.
  Mode 9 still showed DF1. `$E0` now writes the page `$51` selects, and port
  `$E3` is new.
- **The screen copy is now 16 KB, not 48 KB.** Nothing but the old `$E0` used
  the other 32 KB. Freeing it makes room for both pages: the RP2040 has 256 KB of
  main RAM, and the firmware now uses about 220 KB of it.
- **Register `$48` wraps at 16 KB.** It reads the screen copy through the index,
  so an index of `$4000` or more now reads from the start.

## How it is drawn

The VGA pins take colour bits in GGGRRRBB order, the same order as the pixel
bytes. So drawing a line is one 512-byte copy from the page into the line
buffer, with 64 pixels of border on each side. Each line is sent twice, as in
the other modes.

## Board test

[`firmware/tests/2068/mode9test.tap`](../firmware/tests/2068/mode9test.tap)
is a test to run on a TS2068 with PicoVideo. Rebuild it with
`firmware/tests/2068/build.sh`, which needs zmakebas and sjasmplus.

1. **Register checks, in BASIC.** It checks that `$50` and `$51` read back,
   that `$52` and `$53` read `$FF`, and that `$48` still reads the screen copy
   and wraps at 16 KB. It stops at once on firmware without mode 9, which answers
   `$FF` for `$51`.
2. **The pictures, on the VGA screen.** A key moves on from each:
   - **Page 0**, written while the BASIC screen is still shown: all 256 colours
     in a 16 × 16 grid, with a blue border.
   - **Page 1**, written while page 0 is shown: diagonal bands in a white frame.
     The address-wrap writes show on the frame: on the top line, pixels 0–7 red
     and 8–15 green; the bottom-right pixel red.
   - **Page flipping:** the two pages swap every half second until a key, and no
     frame should be half one page and half the other.

### Everything at once

[`examples/demo/picovideo-test.tap`](../examples/demo/picovideo-test.tap) is
the 4.6 feature demo with mode 9 added, built with
`python3 examples/demo/build.py --test`. It runs by itself in 6 minutes 22
seconds, so it rechecks every other mode on the same firmware. **N** skips to
the next scene.

- **Mode 9 (4:56).** A title card, printed in mode 0 while page 0 is drawn
  behind it. Then the 256-colour grid with a blue border, page 1 with its wrap
  marks, and the two pages swapping every half second.
- **Read it back (5:20).** Fifteen checks: the demo's twelve (its first,
  *Version 4.7*, expects `$47`), then
  *Mode 9 pages* (`$50` and `$51` read back), *No memory window* (`$52` and
  `$53` read `$FF`) and *Video copy is 16K* (index `$4000` reads byte 0).
  On firmware 4.6 the version check and the first and last of these fail. *No memory window* fails on
  the HDMI card, which has the window.

The 4.6 demo, `picovideo-demo.tap`, is built from the same source without
`--test` and is unchanged.

The HDMI card's
[`test/2068/hi8test.asm`](https://github.com/timex-sinclair-projects/PicoVideoHDMI/blob/main/test/2068/hi8test.asm)
also works here for its port route (`$E0`). Its memory-window route needs the
PLD change.
