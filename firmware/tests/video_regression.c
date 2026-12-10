#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "macros.h"
#include "video_decode.h"

extern unsigned char gUlaColors[64], gUlaEna, gUlaVmode, gUlaAdrReg;
extern unsigned char gTsRegFF, gTsRegFE, gTsRegF4, gTsCol64Ink;
extern unsigned char gVidMode, gBorder, speccyBlack, gDfRam[];
extern unsigned int gHiresAdr;
extern unsigned char gHi8[2][HI8_PAGE], gHi8Show, gHi8Shown, gDatAnswer;
extern unsigned char biColor[4];
extern unsigned char gAttr, gBmap, gPalInk, gPalPaper, gFlashMask;
extern const unsigned char tsColors[], speccyColors[];
void busMain(void);
void getInkPaper(void);
void makeScanLine(unsigned char *, unsigned int);

typedef struct {
    unsigned short address;
    unsigned char data, mode, border, attribute;
    bool memory;
} Write;
static Write writes[1024];
static unsigned int count, current, selects;
static uint32_t page;
static jmp_buf complete;

static void add(unsigned short address, unsigned char data) {
    writes[count].address = address;
    writes[count].memory = false;
    writes[count++].data = data;
    assert(count < 1024);
}
static void reg(unsigned char index, unsigned char value) {
    add(ULA_ADR_REG,index); add(ULA_DAT_REG,value);
}
static void mem(unsigned short address, unsigned char value) {
    add(address,value); writes[count-1].memory=true;
}
static void run(void) {
    current=0; selects=0;
    if(setjmp(complete)==0) busMain();
    assert(current==count);
}
void gpio_init(unsigned int p) {(void)p;}
void gpio_set_dir(unsigned int p,bool b) {(void)p;(void)b;}
void gpio_put(unsigned int p,bool b) {(void)p;(void)b;}
void gpio_init_mask(uint32_t m) {(void)m;}
void gpio_set_dir_out_masked(uint32_t m) {(void)m;}
void gpio_set_dir_in_masked(uint32_t m) {(void)m;}
void gpio_put_masked(uint32_t mask,uint32_t value) {
    if(mask==0x18000000u) page=value;
}
void sleep_us(uint64_t t) {(void)t;}
void irq_set_mask_enabled(uint32_t m,bool b) {(void)m;(void)b;}
bool gpio_get(unsigned int pin) {
    if(pin==13) return true;  /* Z80 write */
    if(pin==12) return writes[current].memory;
    if(pin!=10) return false;
    if(current==count) longjmp(complete,1);
    if(++selects<3) return true;
    selects=0;
    writes[current].mode=gVidMode;
    writes[current].border=gBorder;
    writes[current].attribute=gTsCol64Ink;
    ++current;
    return false;
}
uint32_t gpio_get_all(void) {
    unsigned int value;
    assert(current<count);
    if(page==0) value=writes[current].address&255;
    else if(page==0x08000000u) value=writes[current].address>>8;
    else { assert(page==0x10000000u); value=writes[current].data; }
    return value<<15;
}

static void test_bus_modes(void) {
    count=0;
    reg(0x41,0); reg(0x40,1);
    add(0xff,0x42); /* r130 gameplay: ECM + IRQ inhibited */
    unsigned int gameplay=count-1;
    add(0xff,2);    /* ECM, IRQ enabled */
    add(0xfe,5);    /* ordinary border write must preserve ECM */
    add(0xff,0);    /* menu */
    add(0xff,0x41); /* alternate HOME display while loading */
    unsigned int loading=count-1;
    add(0xff,0x42); /* gameplay again */
    unsigned int resume=count-1;
    reg(0x41,5); add(0xff,2); /* explicit 80-column custom mode */
    unsigned int text=count-1;
    reg(0x41,2); add(0xff,0); /* explicit legacy ECM selection */
    unsigned int fixed_ecm=count-1;
    reg(0x41,0x80); add(0xff,2); /* explicit fixed normal */
    unsigned int fixed_normal=count-1;
    reg(0x41,0); /* back to native mode tracking immediately */
    unsigned int follow=count-1;
    reg(0x40,0); add(0xff,1);
    unsigned int native=count-1;
    run();
    assert(writes[gameplay].mode==2);
    assert(writes[gameplay+1].mode==2 && writes[gameplay+2].mode==2);
    assert(writes[loading].mode==1 && writes[resume].mode==2);
    assert(writes[text].mode==5 && writes[fixed_ecm].mode==2);
    assert(writes[fixed_normal].mode==0 && writes[follow].mode==2);
    assert(writes[native].mode==1);
}

static void test_bus_colors(void) {
    count=0;
    for(unsigned int i=0;i<64;++i) reg(i,(unsigned char)i);
    reg(0x41,0); reg(0x40,1);
    unsigned int first=count;
    for(unsigned int i=0;i<8;++i) add(0xfe,(unsigned char)(0xa0|i));
    unsigned int colors=count;
    for(unsigned int i=0;i<256;++i) add(0xff,(unsigned char)i);
    run();
    for(unsigned int i=0;i<8;++i) assert(writes[first+i].border==8+i);
    for(unsigned int i=0;i<256;++i) {
        unsigned int ink=(i>>3)&7, paper=7-ink;
        assert(writes[colors+i].attribute==ink+8*paper);
    }
}

static void test_renderer(void) {
    for(unsigned int i=0;i<64;++i) gUlaColors[i]=(unsigned char)(i+32);
    for(unsigned int ula=0;ula<2;++ula)
    for(unsigned int black=0;black<2;++black)
    for(unsigned int flash=0;flash<2;++flash)
    for(unsigned int attr=0;attr<256;++attr) {
        gUlaEna=(unsigned char)ula; speccyBlack=(unsigned char)black;
        gFlashMask=flash?255:0; gAttr=(unsigned char)attr; gBmap=0xa5;
        getInkPaper();
        unsigned int ink=attr&7, paper=(attr>>3)&7, bright=(attr>>6)&1;
        if(ula) {
            unsigned int bank=16*(attr>>6);
            assert(gPalInk==gUlaColors[bank+ink]);
            assert(gPalPaper==gUlaColors[bank+8+paper]);
            assert(gBmap==0xa5); /* FLASH is a palette selector in ULAplus. */
        } else {
            const unsigned char *palette=black?speccyColors:tsColors;
            assert(gPalInk==palette[8*bright+ink]);
            assert(gPalPaper==palette[8*bright+paper]);
            assert(gBmap==(unsigned char)(0xa5^((attr&128)?gFlashMask:0)));
        }
    }
    unsigned char output[640];
    unsigned char used[6144]={0};
    memset(gDfRam,0,16384);
    gUlaEna=1; gBorder=17; gVidMode=2;
    for(unsigned int y=0;y<192;++y) {
        unsigned int offset=((y&192)<<5)|((y&56)<<2)|((y&7)<<8);
        for(unsigned int x=0;x<32;++x) {
            assert(!used[offset+x]); used[offset+x]=1;
            gDfRam[offset+x]=(unsigned char)((x+y)&1?0x55:0xaa);
            /* A different attribute per scanline, deliberately unlike DF1. */
            gDfRam[8192+offset+x]=(unsigned char)((y*7+x*11)&255);
        }
        makeScanLine(output,y);
        for(unsigned int x=0;x<32;++x) {
            unsigned int attr=gDfRam[8192+offset+x], bank=16*(attr>>6);
            unsigned int bits=gDfRam[offset+x];
            for(unsigned int bit=0;bit<8;++bit) {
                unsigned char color=gUlaColors[bank+((bits&(128>>bit))?(attr&7):(8+((attr>>3)&7)))];
                assert(output[64+16*x+2*bit]==color);
                assert(output[65+16*x+2*bit]==color);
            }
        }
        for(unsigned int i=0;i<64;++i) assert(output[i]==17 && output[576+i]==17);
    }
    for(unsigned int i=0;i<6144;++i) assert(used[i]);
}

static void test_banking(void) {
    memset(gDfRam,0xcc,16384);
    count=0;
    reg(0x43,0); /* no DF1->DF2 write mirror */
    add(0xe1,0x34); add(0xe2,0x12);
    add(0xf4,0); /* this must not fall through to the E1 address register */
    mem(0x4000,0x11); mem(0x5fff,0x22);
    mem(0x6000,0x33); mem(0x77ff,0x44);
    add(0xf4,0x0c); /* both display chunks banked away */
    mem(0x4000,0x91); mem(0x6000,0x92);
    add(0xff,0x82); /* EXROM selection does not make banked chunks HOME */
    mem(0x4000,0x93); mem(0x6000,0x94);
    add(0xf4,0x04); /* only DF2 is HOME */
    mem(0x4000,0x95); mem(0x6001,0x55);
    add(0xf4,0x08); /* only DF1 is HOME */
    mem(0x4001,0x66); mem(0x6000,0x96);
    add(0xf4,0);
    reg(0x43,1);
    mem(0x4100,0x77); /* mirror writes to DF2; leave DF1 alone */
    mem(0x6101,0x88);
    run();
    assert(gHiresAdr==0x1234);
    assert(gDfRam[0]==0x11 && gDfRam[0x1fff]==0x22);
    assert(gDfRam[8192]==0x33 && gDfRam[8192+0x17ff]==0x44);
    assert(gDfRam[1]==0x66 && gDfRam[8193]==0x55);
    assert(gDfRam[0x100]==0xcc && gDfRam[8192+0x100]==0x77);
    assert(gDfRam[8192+0x101]==0x88);
}

static void mb(unsigned char r, unsigned char v) { add(0xfd,r); add(0xfc,v); }

static void test_megabank(void) {
    memset(gDfRam,0xcc,16384);
    count=0;
    reg(0x43,0); add(0xf4,0);
    mb(0x02,5);                     /* bank 5 owns chunk 2 */
    mem(0x4000,0x11); mem(0x6000,0x12);
    mb(0x03,7);                     /* and bank 7 chunk 3 */
    mem(0x4001,0x13); mem(0x6001,0x14);
    mb(0x0a,3); mb(0x0b,1);         /* SUB2, SUB3: still owned */
    mem(0x4002,0x15); mem(0x6002,0x16);
    mb(0x10,0xff); mb(0x04,0);      /* WPROT, OWN4: not chunks 2 or 3 */
    mem(0x4003,0x17); mem(0x6003,0x18);
    mb(0x02,0);                     /* chunk 2 back to the 2068 */
    mem(0x4004,0x19); mem(0x6004,0x1a);
    mb(0x03,0xfe);                  /* FEh is "none" */
    mem(0x4005,0x1b); mem(0x6005,0x1c);
    mb(0x03,0xfd);                  /* bank 253 */
    mem(0x6006,0x1d);
    mb(0x03,0xff);                  /* FFh is "none" */
    mem(0x6007,0x1e);
    mb(0x02,1);                     /* bank 1 */
    mem(0x4008,0x1f);
    add(0xfffd,0x05); add(0xbffd,0x42); /* a Spectrum 128 AY write: A7-A0 is FDh, FCh untouched */
    mem(0x4009,0x20);
    add(0xfc,0);                    /* FCh writes register 05h, not OWN2 */
    mem(0x400a,0x21);
    mb(0x02,0);
    mem(0x400b,0x22);
    mb(0x02,9); reg(0x43,1);        /* DF2 mirror: chunk 2 owned, not copied */
    mem(0x4100,0x23);
    mb(0x02,0); mem(0x4101,0x24);
    reg(0x43,0); add(0xf4,0x04); mb(0x02,0); /* HSR still applies with no owner */
    mem(0x400c,0x25);
    add(0xf4,0);
    run();
    assert(gDfRam[0]==0xcc && gDfRam[8192]==0x12);
    assert(gDfRam[1]==0xcc && gDfRam[8193]==0xcc);
    assert(gDfRam[2]==0xcc && gDfRam[8194]==0xcc);
    assert(gDfRam[3]==0xcc && gDfRam[8195]==0xcc);
    assert(gDfRam[4]==0x19 && gDfRam[8196]==0xcc);
    assert(gDfRam[5]==0x1b && gDfRam[8197]==0x1c);
    assert(gDfRam[8198]==0xcc && gDfRam[8199]==0x1e);
    assert(gDfRam[8]==0xcc && gDfRam[9]==0xcc && gDfRam[10]==0xcc);
    assert(gDfRam[11]==0x22);
    assert(gDfRam[8192+0x100]==0xcc && gDfRam[0x100]==0xcc);
    assert(gDfRam[8192+0x101]==0x24);
    assert(gDfRam[12]==0xcc);
}

static void test_mode9(void) {
    memset(gHi8,0xcc,sizeof gHi8);
    memset(gDfRam,0xdd,DF_RAM_SIZE);
    count=0;
    reg(0x43,0); reg(0x41,0); reg(0x40,0); add(0xff,0); add(0xf4,0);
    /* page 0, written before mode 9 is on */
    add(0xe1,0x34); add(0xe2,0x12); add(0xe3,0x01); add(0xe0,0x11); add(0xe0,0x22);
    unsigned int before=count-1;
    reg(0x41,9); reg(0x40,1);
    unsigned int on=count-1;
    add(0xfe,3); /* BORDER keeps its normal color in mode 9 */
    unsigned int border=count-1;
    /* the last byte of page 1, then wrap to its start */
    reg(0x51,1);
    add(0xe1,0xff); add(0xe2,0x7f); add(0xe3,0x01); add(0xe0,0x33); add(0xe0,0x44);
    /* E3h after E2h can point past the page: the write wraps to the start */
    add(0xe1,0x00); add(0xe2,0xff); add(0xe3,0x01); add(0xe0,0x55);
    reg(0x50,3); /* shows page 1: bit 0 */
    reg(0x51,0);
    add(ULA_ADR_REG,0x50); unsigned int show=count-1;
    add(ULA_ADR_REG,0x51); unsigned int write=count-1;
    add(ULA_ADR_REG,0x52); unsigned int window=count-1;
    reg(0x41,0);
    add(0xfe,3);
    unsigned int off=count-1;
    run();
    assert(writes[before].mode==0 && writes[on].mode==9);
    assert(writes[border].border==tsColors[3]);
    assert(writes[off].mode==0 && writes[off].border==gUlaColors[8+3]);
    assert(gHi8[0][0x11234]==0x11 && gHi8[0][0x11235]==0x22);
    assert(gHi8[1][HI8_PAGE-1]==0x33);
    assert(gHi8[1][0]==0x55 && gHi8[1][1]==0xcc); /* 0x44 then overwritten by 0x55 */
    assert(gHiresAdr==1 && gHi8Show==1);
    for(unsigned int i=0;i<DF_RAM_SIZE;++i) assert(gDfRam[i]==0xdd);
    (void)show; (void)write; (void)window;
    /* what reads of $50, $51 and $52 would answer */
    gUlaAdrReg=0x50; count=0; reg(0x50,3); run(); assert(gDatAnswer==3);
    count=0; reg(0x51,1); run(); assert(gDatAnswer==1);
    count=0; add(ULA_ADR_REG,0x52); run(); assert(gDatAnswer==0xff);
    count=0; reg(0x51,0); run();

    /* the renderer copies the shown page's line between the borders */
    unsigned char guarded[700];
    unsigned char *output=guarded+16;
    for(unsigned int p=0;p<2;++p)
    for(unsigned int i=0;i<HI8_PAGE;++i) gHi8[p][i]=(unsigned char)(i*7+i/512+p*101);
    gVidMode=VID_HIRES8; gBorder=0x3d;
    for(unsigned int p=0;p<2;++p)
    for(unsigned int y=0;y<192;++y) {
        gHi8Shown=(unsigned char)p;
        memset(guarded,0xce,sizeof guarded);
        makeScanLine(output,y);
        assert(memcmp(output+64,&gHi8[p][y*512],512)==0);
        for(unsigned int i=0;i<64;++i) assert(output[i]==0x3d && output[576+i]==0x3d);
        for(unsigned int i=0;i<16;++i) assert(guarded[i]==0xce);
        for(unsigned int i=656;i<sizeof guarded;++i) assert(guarded[i]==0xce);
    }
    gHi8Shown=0;
}

static void test_quad_and_extended_bounds(void) {
    unsigned char guarded[1100];
    unsigned char *output=guarded+16;
    for(unsigned int i=0;i<4;++i) biColor[i]=(unsigned char)(0x30+i);
    gVidMode=VID_QCOLOR; gBorder=0x7a;
    for(unsigned int y=0;y<192;++y) {
        for(unsigned int x=0;x<32;++x) {
            gDfRam[y*32+x]=(unsigned char)(y*17+x*11);
            gDfRam[DF2_OFFSET+y*32+x]=(unsigned char)(y*13+x*7);
        }
        memset(guarded,0xce,sizeof guarded);
        makeScanLine(output,y);
        for(unsigned int x=0;x<32;++x)
        for(unsigned int half=0;half<2;++half)
        for(unsigned int pair=0;pair<4;++pair) {
            unsigned int byte=gDfRam[(half?DF2_OFFSET:0)+y*32+x];
            unsigned int offset=64+x*16+half*8+pair*2;
            unsigned char expected=biColor[(byte>>(6-2*pair))&3];
            assert(output[offset]==expected && output[offset+1]==expected);
        }
        for(unsigned int i=0;i<16;++i) assert(guarded[i]==0xce);
        for(unsigned int i=656;i<sizeof guarded;++i) assert(guarded[i]==0xce);
        for(unsigned int i=0;i<64;++i) assert(output[i]==0x7a && output[576+i]==0x7a);
    }
}

/* Every nonblack normal color must be dimmer than its BRIGHT version in
 * each channel the BRIGHT color uses, and never the same color. */
static void test_palette_headroom(void) {
    static const unsigned char shift[3]={5,2,0}, mask[3]={7,7,3};
    for(unsigned int c=1;c<8;++c) {
        unsigned char normal=tsColors[c], bright=tsColors[c+8];
        assert(normal!=bright);
        assert(speccyColors[c]==normal && speccyColors[c+8]==bright);
        for(unsigned int k=0;k<3;++k) {
            unsigned int n=(normal>>shift[k])&mask[k], b=(bright>>shift[k])&mask[k];
            assert(n<=b);
            if(b) assert(n<b);
        }
    }
}

int main(void) {
#if defined(_WIN32)
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0,_WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    for(unsigned int ena=0;ena<2;++ena)
    for(unsigned int mode=0;mode<256;++mode)
    for(unsigned int native=0;native<256;++native)
        assert(pv_video_mode(ena,mode,native)==((ena && mode)?(mode%16):(native%8)));
    test_palette_headroom();
    test_bus_modes();
    test_bus_colors();
    test_banking();
    test_megabank();
    test_renderer();
    test_quad_and_extended_bounds();
    test_mode9();
    unsigned short frames=0;
    unsigned char mask=0;
    for(unsigned int i=1;i<=128;++i) {
        pv_flash_frame(&frames,&mask);
        assert(frames==i%32);
        assert(mask==((i/32)%2?255:0));
    }
    puts("PASS: normal/BRIGHT palette headroom, actual bus writes, r130 modes, border, native 64-column colors, banking/mirroring, Megabank chunk owners, 256 attributes, 192 ECM scanlines, quad-color bounds/rows, mode 9 pages/ports/border/rendering, and 32-frame FLASH.");
    return 0;
}
