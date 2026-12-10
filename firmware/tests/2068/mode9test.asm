; Mode 9 board test for PicoVideo: 512 x 192, a byte a pixel (GGGRRRBB), two pages.
; Build: firmware/tests/2068/build.sh. Loaded at 49152 by mode9test.bas, which
; CLEARs 32767 and runs the register checks first.
;
; Watch the VGA screen. A key moves on:
;   1. Page 0 is written through port E0h while the BASIC screen is still shown
;      (port E0h writes in any mode). Then mode 9 comes on, showing page 0 with a
;      blue border: all 256 colours in a 16 x 16 grid of blocks 32 pixels wide and
;      12 lines tall, colour = row * 16 + column. Black is at the top left and
;      white at the bottom right. Across a row, blue steps up within each group of
;      4 blocks and red's two low bits from group to group; down the screen, red's
;      top bit alternates row by row and green steps up every two rows.
;   2. Page 1 is written while page 0 stays on screen, then shown: diagonal
;      colour bands inside a one-pixel white frame on all 4 edges. Two address
;      wraps are written last, so on the frame:
;        - pixels 0-7 of the top line are red, and 8-15 green;
;        - the bottom-right pixel is red.
;   3. The two pages swap every half second, timed from port 20h's VSync, until
;      a key. Each swap should be clean, with no half-and-half frame.
;   4. Back to BASIC, with mode 9 off and both registers back at 0.
; Interrupts stay off throughout.
;
; The TS2068 also takes even ports E0h and E2h as port FEh, so while a page is
; written its speaker buzzes and its own border flickers. PicoVideo's border
; should not change.

        DEVICE NOSLOT64K
        ORG 49152

BORDCR  equ 23624
ULAREG  equ 0BF3Bh
ULADAT  equ 0FF3Bh
RED     equ 1Ch                 ; GGGRRRBB
GREEN   equ 0E0h

start:
        di
        ld (savedSP),sp
        ld sp,stackTop

; ---- 1. Page 0 through port E0h, still in mode 0
        ld a,51h                ; write page 0
        ld e,0
        call ureg
        xor a                   ; address 0
        out (0E1h),a
        out (0E2h),a
        out (0E3h),a
        ld c,0E0h
        ld d,0                  ; colour of the row's first block: row * 16
        ld h,16                 ; rows of blocks
.row:   ld l,12                 ; lines in a row
.line:  ld a,d
        ld e,16                 ; blocks in a line
.blk:   ld b,32                 ; pixels in a block
.px:    out (c),a
        djnz .px
        inc a
        dec e
        jr nz,.blk
        dec l
        jr nz,.line
        ld a,d
        add a,16
        ld d,a
        dec h
        jr nz,.row

        ld a,50h                ; show page 0
        ld e,0
        call ureg
        ld a,41h                ; mode 9
        ld e,9
        call ureg
        ld a,40h                ; needs 40h non-zero
        ld e,1
        call ureg
        ld a,1                  ; blue border
        out (0FEh),a
        call waitkey

; ---- 2. Page 1, while page 0 is shown
        ld a,51h
        ld e,1
        call ureg
        xor a
        out (0E1h),a
        out (0E2h),a
        out (0E3h),a
        ld c,0E0h
        ld e,0                  ; line y
.y1:    ld a,e
        or a
        jr z,.edge
        cp 191
        jr z,.edge
        ld a,0FFh               ; left edge
        out (c),a
        ld a,e                  ; then x + 2y for x = 1..510
        add a,a
        inc a
        ld b,255
.p1:    out (c),a
        inc a
        djnz .p1
        ld b,255
.p2:    out (c),a
        inc a
        djnz .p2
        ld a,0FFh               ; right edge
        out (c),a
        jr .next
.edge:  ld a,0FFh               ; top and bottom lines: white
        ld b,0
.p3:    out (c),a
        djnz .p3
.p4:    out (c),a
        djnz .p4
.next:  inc e
        ld a,e
        cp 192
        jr nz,.y1

; An address past the page wraps to its start: E3h then E2h make 1FF00h.
        xor a
        out (0E1h),a
        ld a,1
        out (0E3h),a
        ld a,0FFh
        out (0E2h),a
        ld a,GREEN              ; 16 green pixels from the top left
        ld b,16
.g:     out (c),a
        djnz .g
; The last byte of the page, then the address moves on and wraps.
        ld a,0FFh
        out (0E1h),a
        ld a,7Fh
        out (0E2h),a
        ld a,1
        out (0E3h),a            ; 17FFFh: the bottom-right pixel
        ld a,RED                ; it, then 8 from the top left, over the green
        ld b,9
.r:     out (c),a
        djnz .r

        ld a,50h                ; show page 1
        ld e,1
        call ureg
        call waitkey

; ---- 3. Swap pages every 30 frames
        ld d,1                  ; page shown
.flip:  ld b,30
.fr:    call vsync
        call keys
        jr nz,.done
        djnz .fr
        ld a,d
        xor 1
        ld d,a
        ld e,a
        ld a,50h
        push de
        call ureg
        pop de
        jr .flip
.done:  call keys                ; wait for the key to be let go
        jr nz,.done

; ---- 4. Back as it was
        ld a,41h
        ld e,0
        call ureg
        ld a,40h
        ld e,0
        call ureg
        ld a,50h
        ld e,0
        call ureg
        ld a,51h
        ld e,0
        call ureg
        ld a,(BORDCR)
        rrca
        rrca
        rrca
        and 7
        out (0FEh),a
        ld sp,(savedSP)
        ei
        ret

; Write E to register A (ULAplus / PicoVideo). BC changes.
ureg:   ld bc,ULAREG
        out (c),a
        ld b,ULADAT >> 8
        out (c),e
        ret

; Wait for the start of the next VSync pulse (port 20h bit 7 going low).
; Gives up after about half a second, so a missing VSync can't hang the 2068.
vsync:  push bc
        push hl
        ld hl,0
.hi:    in a,(20h)
        rla
        jr c,.lo
        dec hl                  ; in the pulse now: wait for it to end
        ld a,h
        or l
        jr nz,.hi
        jr .out
.lo:    in a,(20h)
        rla
        jr nc,.out
        dec hl
        ld a,h
        or l
        jr nz,.lo
.out:   pop hl
        pop bc
        ret

waitkey:
.up1:   call keys
        jr nz,.up1
.down:  call keys
        jr z,.down
.up2:   call keys
        jr nz,.up2
        ld bc,0
.wait:  dec bc
        ld a,b
        or c
        jr nz,.wait
        ret

keys:   xor a
        in a,(0FEh)
        cpl
        and 1Fh
        ret

savedSP: dw 0

        ds 64
stackTop:

        SAVEBIN "mode9test.bin", start, $ - start
