#! zmakebas -a 10 -n mode9test
10 REM PicoVideo mode 9 board test. Checks registers, then draws.
20 CLEAR 32767: LET p=0: LET f=0: LET r=48955: LET d=65339
30 CLS: PRINT "PicoVideo mode 9 test": PRINT
40 OUT r,127: IF IN r<>127 THEN PRINT "No PicoVideo found": STOP
50 PRINT "version ";IN d
60 OUT r,81: LET g=IN d: IF g=255 THEN PRINT "This firmware has no mode 9": STOP
70 LET w=0: LET n$="$51 at start": GO SUB 900
80 OUT r,80: OUT d,3: LET g=IN d: LET w=3: LET n$="$50 reads back": GO SUB 900
90 OUT r,81: OUT d,1: LET g=IN d: LET w=1: LET n$="$51 reads back": GO SUB 900
100 OUT r,82: LET g=IN d: LET w=255: LET n$="$52, no window": GO SUB 900
110 OUT r,83: LET g=IN d: LET w=255: LET n$="$53, no window": GO SUB 900
120 OUT r,80: OUT d,0: OUT r,81: OUT d,0
130 REM screen copy: index 1800h, the first attribute
140 OUT r,68: OUT d,0: OUT r,69: OUT d,24: OUT r,72
150 LET g=IN d: LET w=PEEK 22528: LET n$="$48 screen copy": GO SUB 900
160 REM the copy is 16 KB now: index 3FFFh, then it wraps to 0
170 POKE 16384,170
180 OUT r,68: OUT d,255: OUT r,69: OUT d,63: OUT r,72
190 LET g=IN d: LET g=IN d: LET w=170: LET n$="$48 wraps at 16K": GO SUB 900
200 POKE 16384,0
210 PRINT: PRINT p;" passed, ";f;" failed": PRINT
220 PRINT "Now watch the VGA screen.": PRINT "A key moves on:"
230 PRINT " 1 colour grid, blue border"
240 PRINT " 2 frame and bands; top left"
250 PRINT "   8 red, 8 green, bottom"
260 PRINT "   right pixel red"
270 PRINT " 3 pages swap until a key"
280 PRINT "The 2068 buzzes while drawing."
290 LOAD "" CODE 49152
300 RANDOMIZE USR 49152
310 PRINT "Back in BASIC: test done."
900 IF g=w THEN LET p=p+1: PRINT n$;": ";g;" ok": RETURN
910 LET f=f+1: PRINT n$;": ";g;" WANT ";w: RETURN
