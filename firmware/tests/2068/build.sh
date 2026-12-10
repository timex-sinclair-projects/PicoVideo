#!/bin/sh
# Build the TS2068 board tests into .tap files here. Needs zmakebas and sjasmplus.
set -e
cd "$(dirname "$0")"
ZMAKEBAS=${ZMAKEBAS:-zmakebas}

bas() {   # bas name: BASIC from name.bas, options from its #! zmakebas line
    opts=$(sed -n '1s/^#! zmakebas //p' "$1.bas")
    sed '/^#!/d' "$1.bas" > "$1.src"
    $ZMAKEBAS $opts -o "$1.tap" "$1.src"
    rm "$1.src"
}

bas mode9test
sjasmplus --nologo --msg=war mode9test.asm
python3 codetap.py mode9test.tap mode9testc 49152 mode9test.bin
rm mode9test.bin
