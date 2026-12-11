/* mode9.c - mode 9: 512 x 192, a byte a pixel, two pages (firmware 4.7) */
#include <stdio.h>
#include <string.h>
#include <arch/z80.h>
#include "picovideo.h"
unsigned char line[512];
unsigned char ramp[768];        /* 0, 1 ... 255, 0, 1 ... */

/* Point port $E0 at the start of a page. */
void page_start(unsigned char page)
{
    pv_write(PV_PAGE_WRITE, page);
    outp(0xE1, 0);  outp(0xE2, 0);  outp(0xE3, 0);
}

/* Send one 512-byte line to port $E0. OTIR is fine: PicoVideo decodes
   $E0 on its low byte only. A count of 0 sends 256. */
void send_line(unsigned char *p)
{
    z80_otir(p, 0xE0, 0);
    z80_otir(p + 256, 0xE0, 0);
}

main()
{
    unsigned int i;
    unsigned char y, b;

    /* Page 0: all 256 colors, 16 x 16 blocks of 32 pixels by 12 lines.
       The BASIC screen is still shown: $E0 writes in any mode. */
    page_start(0);
    for (y = 0; y < 192; y++) {
        if (y % 12 == 0)
            for (b = 0; b < 16; b++)
                memset(line + 32 * b, (y / 12) * 16 + b, 32);
        send_line(line);
    }

    /* Mode 9 on, showing page 0 */
    pv_write(PV_PAGE_SHOW, 0);
    pv_write(PV_MODE, 9);
    pv_write(PV_ULA_ENABLE, 1);         /* mode 9 needs $40 on */

    /* Page 1, drawn while page 0 is on screen: diagonal bands,
       color x + 2y, so each line starts 2 further along the ramp */
    for (i = 0; i < 768; i++) ramp[i] = i;
    page_start(1);
    for (y = 0; y < 192; y++) send_line(ramp + ((2 * y) & 255));
    while (getk()) ;  while (!getk()) ;
    pv_write(PV_PAGE_SHOW, 1);          /* shows from the next frame */
    while (getk()) ;  while (!getk()) ;

    /* Back to the normal screen; $40 off first, so it never goes black */
    pv_write(PV_ULA_ENABLE, 0);  pv_write(PV_MODE, 0);
    pv_write(PV_PAGE_SHOW, 0);  pv_write(PV_PAGE_WRITE, 0);
    outp(0xFE, (*(unsigned char *)23624 >> 3) & 7);   /* the 2068's border */
}
