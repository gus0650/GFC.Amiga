/* a500lib.h 0.1.1 - single-header Amiga 500 (OCS) game library for vbcc
 *
 * GENERATED from engine/ by tools/amalgamate.py - edit the files in engine/.
 *
 * In exactly ONE .c file:
 *     #define A500LIB_IMPLEMENTATION
 *     #include "a500lib.h"
 * Everywhere else just #include "a500lib.h".
 */
#ifndef A500LIB_H
#define A500LIB_H
#define A500LIB_VERSION "0.1.1"

/* ---- hw.h ---- */
/* hw.h - Amiga OCS hardware definitions, no NDK needed.
 * Register offsets are relative to $DFF000 and can be used directly in
 * copper lists (cop_move(BPLCON0, ...)) or with REGW()/REGL().
 */
#ifndef HW_H
#define HW_H

/* Lets host compilers / IntelliSense parse vbcc-specific keywords. */
#ifndef __VBCC__
#define __chip
#define __reg(x)
#endif

typedef unsigned char  UBYTE;
typedef signed char    BYTE;
typedef unsigned short UWORD;
typedef signed short   WORD;
typedef unsigned long  ULONG;
typedef signed long    LONG;
typedef int            BOOL;
#ifndef NULL
#define NULL ((void *)0)
#endif

#define CUSTOM_BASE 0xdff000UL
#define REGW(o) (*(volatile UWORD *)(CUSTOM_BASE + (o)))
#define REGL(o) (*(volatile ULONG *)(CUSTOM_BASE + (o)))

/* --- custom chip registers (offsets) --- */
#define DMACONR  0x002
#define VPOSR    0x004
#define VHPOSR   0x006
#define JOY0DAT  0x00a
#define JOY1DAT  0x00c
#define CLXDAT   0x00e
#define POTGOR   0x016
#define INTENAR  0x01c
#define INTREQR  0x01e
#define BLTCON0  0x040
#define BLTCON1  0x042
#define BLTAFWM  0x044
#define BLTALWM  0x046
#define BLTCPT   0x048
#define BLTBPT   0x04c
#define BLTAPT   0x050
#define BLTDPT   0x054
#define BLTSIZE  0x058
#define BLTCMOD  0x060
#define BLTBMOD  0x062
#define BLTAMOD  0x064
#define BLTDMOD  0x066
#define BLTADAT  0x074
#define COP1LC   0x080
#define COPJMP1  0x088
#define DIWSTRT  0x08e
#define DIWSTOP  0x090
#define DDFSTRT  0x092
#define DDFSTOP  0x094
#define DMACON   0x096
#define CLXCON   0x098
#define INTENA   0x09a
#define INTREQ   0x09c
#define ADKCON   0x09e
#define BPL1PTH  0x0e0          /* BPLxPTH = BPL1PTH + 4*(x-1) */
#define BPLCON0  0x100
#define BPLCON1  0x102
#define BPLCON2  0x104
#define BPL1MOD  0x108
#define BPL2MOD  0x10a
#define SPR0PTH  0x120          /* SPRxPTH = SPR0PTH + 4*x */
#define COLOR00  0x180          /* COLORxx = COLOR00 + 2*xx */

/* DMACON bits */
#define DMAF_SETCLR  0x8000
#define DMAF_BBUSY   0x4000
#define DMAF_BLTPRI  0x0400
#define DMAF_MASTER  0x0200
#define DMAF_RASTER  0x0100
#define DMAF_COPPER  0x0080
#define DMAF_BLITTER 0x0040
#define DMAF_SPRITE  0x0020
#define DMAF_AUDIO   0x000f

/* INTENA/INTREQ bits */
#define INTF_SETCLR  0x8000
#define INTF_INTEN   0x4000
#define INTF_EXTER   0x2000
#define INTF_BLIT    0x0040
#define INTF_VERTB   0x0020
#define INTF_COPER   0x0010
#define INTF_PORTS   0x0008

/* CIA-A */
#define CIAA_PRA (*(volatile UBYTE *)0xbfe001)

/* PAL lowres display */
#define SCREEN_W 320
#define SCREEN_H 256

#endif

/* ---- sys.h ---- */
/* sys.h - take over / give back the machine, frame sync, memory, random */
#ifndef SYS_H
#define SYS_H

/* Call sys_init() first and sys_exit() before main() returns.
   sys_init() returns 0 if graphics.library can't be opened. */
BOOL  sys_init(void);
void  sys_exit(void);

extern volatile ULONG sys_frame_count;    /* +1 every vertical blank */
extern void (*sys_vbl_hook)(void);        /* optional, runs in the VBL interrupt */
extern volatile UBYTE key_state[128];     /* 1 = raw key held (see input.h) */
extern volatile UBYTE key_pressed[128];   /* set on key down, cleared by key_hit() */

void  sys_wait_vbl(void);                 /* wait for the next vertical blank */
void  sys_wait_line(UWORD line);          /* wait for raster line 0..312 */

/* Chip RAM at run time (alternative to static __chip arrays).
   Freed automatically by sys_exit(). Returns NULL when out of memory. */
void *sys_alloc_chip(ULONG bytes);

UWORD sys_rand(void);                     /* 16-bit xorshift */
void  sys_srand(UWORD seed);
#endif

/* ---- copper.h ---- */
/* copper.h - build copper lists in chip memory */
#ifndef COPPER_H
#define COPPER_H

void   cop_begin(UWORD *chipbuf);          /* start writing at chipbuf */
void   cop_move(UWORD reg, UWORD val);     /* MOVE val -> custom register */
void   cop_wait(UWORD y, UWORD x);         /* WAIT for raster y (0..312), x (0..226) */
void   cop_end(void);                      /* end of list */
UWORD *cop_pos(void);                      /* current write position */
void   cop_start(UWORD *list);             /* point COP1LC at list, enable copper DMA */

/* y is a raster line: the top of the PAL display window is line 0x2c (44),
   so screen line s is raster line s + 0x2c. */
#define COP_SCREEN_Y(s) ((s) + 0x2c)

#endif

/* ---- display.h ---- */
/* display.h - interleaved bitmaps, PAL lowres display, palette */
#ifndef DISPLAY_H
#define DISPLAY_H

/* Interleaved bitmap: each row stores plane 0, plane 1, ... one after
   another, so one blit covers all planes. Memory must be chip RAM. */
typedef struct {
    UBYTE *data;
    UWORD  w, h, depth;
    UWORD  bpr;                  /* bytes per row of ONE plane */
} Bitmap;

#define BM_BYTES(w, h, d) ((((w) + 15) >> 4) * 2UL * (h) * (d))

void   bm_init(Bitmap *bm, void *chipmem, UWORD w, UWORD h, UWORD depth);
void   bm_plot(Bitmap *bm, WORD x, WORD y, UBYTE color);   /* CPU, slow */
UBYTE *bm_row(const Bitmap *bm, UWORD y, UWORD plane);

/* flags for display_init */
#define DISPLAY_HSCROLL 1   /* enables fine x scrolling; bitmap must be at least
                               x + 336 wide; costs hardware sprite 7 */

void   display_init(const Bitmap *bm, UWORD flags);  /* build copper list, start copper */
void   display_on(void);                             /* enable bitplane/sprite/blitter DMA */
void   display_show(const Bitmap *bm, UWORD x, UWORD y);  /* show bm from (x,y) */
void   pal_set(UWORD first, const UWORD *rgb4, UWORD count);
void   display_set_sprite_ptr(UWORD n, const UWORD *chipdata);  /* NULL = off */

/* Copper effects: returns where the display copper list ends.
   Use: cop_begin(display_cop_user()); cop_wait(...); cop_move(...); cop_end();
   About 900 words are free. */
UWORD *display_cop_user(void);

#endif

/* ---- blit.h ---- */
/* blit.h - blitter: clear, copy, masked bobs. All bitmaps interleaved. */
#ifndef BLIT_H
#define BLIT_H

/* A bob (blitter object). img and mask are interleaved like a Bitmap:
   h rows, each row = depth planes of w/16 words. The mask is the OR of
   all planes, repeated for every plane. w must be a multiple of 16.
   Both must be in chip RAM. */
typedef struct {
    const UWORD *img;
    const UWORD *mask;
    UWORD w, h, depth;
} Bob;

void blit_wait(void);

/* Rectangles are widened to whole 16-pixel words. */
void blit_clear(Bitmap *dst, UWORD x, UWORD y, UWORD w, UWORD h);

/* Copy a rectangle. sx and dx must have the same (x & 15). Both bitmaps
   must have the same depth. Covers whole words. */
void blit_copy(const Bitmap *src, UWORD sx, UWORD sy,
               Bitmap *dst, UWORD dx, UWORD dy, UWORD w, UWORD h);

/* Draw a bob with its mask at any x (cookie cut). Skipped if not fully
   inside the bitmap. */
void blit_bob(Bitmap *dst, const Bob *bob, WORD x, WORD y);

/* Restore the area a bob drawn at (x, y) covered, from a clean copy. */
void blit_restore(const Bitmap *bg, Bitmap *dst, const Bob *bob, WORD x, WORD y);

/* Make a mask from an image (CPU). mask must hold the same words as img. */
void bob_make_mask(const UWORD *img, UWORD *mask, UWORD w, UWORD h, UWORD depth);

#endif

/* ---- sprite.h ---- */
/* sprite.h - virtual sprites (vsprites) and the sprite multiplexer.
 *
 * A VSprite is a 16-pixel-wide, 3-colour hardware-sprite image at any
 * position. The multiplexer sorts all vsprites by y every frame and packs
 * them onto the 8 hardware sprite channels, reusing a channel further
 * down the screen. A channel can take the next vsprite when it starts at
 * least one line below the previous one's last line. A vsprite that finds
 * no free channel is not shown that frame ("dropped").
 *
 * Colours: channels 0+1 use COLOR17-19, 2+3 use COLOR21-23,
 *          4+5 use COLOR25-27, 6+7 use COLOR29-31. Colour 0 is transparent.
 */
#ifndef SPRITE_H
#define SPRITE_H

#ifndef SPR_MAX_VSPRITES
#define SPR_MAX_VSPRITES 32
#endif
#ifndef SPR_CHAN_WORDS
#define SPR_CHAN_WORDS 640    /* chip words per channel and buffer */
#endif

typedef struct {
    const UWORD *data;   /* h lines x 2 words (plane 0, plane 1); any RAM */
    WORD  x, y;          /* screen position of the top-left pixel */
    UWORD h;             /* height in lines */
    UBYTE visible;
    UBYTE channel;       /* set by spr_mux_update: 0-7, or SPR_NONE */
} VSprite;

#define SPR_NONE 0xff

void  vspr_init(VSprite *vs, const UWORD *data, UWORD h);

/* Use hardware channels first .. first+count-1 (default 0..7).
   With DISPLAY_HSCROLL use at most 7 (channel 7 is lost). */
void  spr_mux_init(UBYTE first, UBYTE count);
BOOL  spr_mux_add(VSprite *vs);       /* 0 if the list is full */
void  spr_mux_remove(VSprite *vs);
UWORD spr_mux_update(void);           /* once per frame; returns vsprites dropped */

#endif

/* ---- collide.h ---- */
/* collide.h - collision tests: rectangles, pixel-exact vsprites,
   hardware collision register */
#ifndef COLLIDE_H
#define COLLIDE_H


typedef struct { WORD x, y, w, h; } Rect;

BOOL  rect_overlap(const Rect *a, const Rect *b);
BOOL  rect_contains(const Rect *r, WORD x, WORD y);

/* bounding box, then pixel-exact on the sprite images */
BOOL  vspr_collide(const VSprite *a, const VSprite *b);
BOOL  vspr_rect(const VSprite *a, const Rect *r);

/* Index of the first vsprite in list[0..n-1] that hits a (skipping a
   itself), or -1. */
WORD  vspr_collide_any(const VSprite *a, VSprite *const *list, UWORD n);

/* Hardware: CLXCON selects what is compared, CLXDAT reports hits since
   the last read (reading clears it). Only sees sprites that were shown,
   so with the multiplexer prefer the software tests. */
void  coll_hw_setup(UWORD clxcon);
UWORD coll_hw_read(void);

/* CLXDAT bits */
#define CLX_SPR0_SPR2 0x0200
#define CLX_SPR0_SPR4 0x0400
#define CLX_SPR0_SPR6 0x0800
#define CLX_SPR2_SPR4 0x1000
#define CLX_SPR2_SPR6 0x2000
#define CLX_SPR4_SPR6 0x4000
#define CLX_PF1_SPR0  0x0002   /* odd playfield vs sprite 0/1 */
#define CLX_PF1_PF2   0x0001

#endif

/* ---- tilemap.h ---- */
/* tilemap.h - 16x16 tile maps drawn with the blitter */
#ifndef TILEMAP_H
#define TILEMAP_H

#define TILE_SIZE 16

/* tiles: a Bitmap 16 pixels wide holding all tiles stacked vertically
   (tile n at y = n*16), same depth as the target bitmap. */
typedef struct {
    const Bitmap *tiles;
    UBYTE *map;          /* w*h tile numbers, row by row */
    UWORD  w, h;         /* size in tiles */
} Tilemap;

void  tilemap_init(Tilemap *tm, const Bitmap *tiles, UBYTE *map, UWORD w, UWORD h);
UBYTE tilemap_get(const Tilemap *tm, WORD tx, WORD ty);      /* 0 outside */
void  tilemap_set(Tilemap *tm, UWORD tx, UWORD ty, UBYTE tile);

/* Draw tile (tx,ty) of the map into dst at (dx,dy) pixels (dx multiple of 16). */
void  tilemap_draw_tile(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty,
                        UWORD dx, UWORD dy);
/* Draw tw x th tiles starting at map tile (tx,ty) to the same tile
   position in dst (dst pixel = tile * 16). */
void  tilemap_draw(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty,
                   UWORD tw, UWORD th);

/* Tile under a pixel position, and "does this rectangle touch any tile
   numbered >= solid_from?" for movement collision. */
UBYTE tilemap_at_pixel(const Tilemap *tm, WORD px, WORD py);
BOOL  tilemap_rect_solid(const Tilemap *tm, WORD x, WORD y, WORD w, WORD h,
                         UBYTE solid_from);
#endif

/* ---- input.h ---- */
/* input.h - joysticks, mouse buttons, keyboard */
#ifndef INPUT_H
#define INPUT_H

#define JOY_UP    0x01
#define JOY_DOWN  0x02
#define JOY_LEFT  0x04
#define JOY_RIGHT 0x08
#define JOY_FIRE  0x10

UWORD joy_read(UBYTE port);     /* port 1 = joystick port, 0 = mouse port */
BOOL  mouse_left(void);
BOOL  key_down(UBYTE rawkey);   /* raw key held now */
BOOL  key_hit(UBYTE rawkey);    /* pressed since the last key_hit() call;
                                   catches taps shorter than a frame */

/* raw key codes */
#define KEY_ESC    0x45
#define KEY_SPACE  0x40
#define KEY_RETURN 0x44
#define KEY_UP     0x4c
#define KEY_DOWN   0x4d
#define KEY_RIGHT  0x4e
#define KEY_LEFT   0x4f
#define KEY_F1     0x50
#define KEY_P      0x19
#define KEY_Q      0x10
#define KEY_A      0x20
#define KEY_Z      0x31
#endif

/* ---- audio.h ---- */
/* audio.h - sound effects on Paula's 4 channels (8-bit signed samples) */
#ifndef AUDIO_H
#define AUDIO_H

/* PAL period for a sample rate: 3546895 / rate. e.g. 8000 Hz -> 443 */
#define AUDIO_PERIOD(hz) ((UWORD)(3546895UL / (hz)))

/* Play a sample once on channel ch (0-3). sample must be in chip RAM,
   len in WORDS (bytes / 2), volume 0-64. */
void sfx_play(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume);
/* Same, but loops until sfx_stop(). */
void sfx_loop(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume);
void sfx_stop(UBYTE ch);
void sfx_volume(UBYTE ch, UBYTE volume);
#endif

#endif /* A500LIB_H */

#if defined(A500LIB_IMPLEMENTATION) && !defined(A500LIB_IMPLEMENTED)
#define A500LIB_IMPLEMENTED

/* ---- os.h ---- */
/* os.h - the few AmigaOS calls the library needs, declared with vbcc
   inline syntax so no NDK headers are required. Internal. */
#ifndef OS_H
#define OS_H

#define MEMF_ANY   0UL
#define MEMF_CHIP  2UL
#define MEMF_CLEAR 0x10000UL

#define INTB_PORTS 3
#define INTB_VERTB 5

/* exec struct Interrupt (layout of struct Node + 2 fields) */
typedef struct OsInterrupt {
    struct OsInterrupt *succ, *pred;
    UBYTE type;           /* NT_INTERRUPT = 2 */
    BYTE  pri;
    const char *name;
    void *data;
    void *code;
} OsInterrupt;

#define OS_SYSBASE (*(void **)4)

#ifdef __VBCC__
void  __os_Forbid(__reg("a6") void *) = "\tjsr\t-132(a6)";
void  __os_Permit(__reg("a6") void *) = "\tjsr\t-138(a6)";
void  __os_AddIntServer(__reg("a6") void *, __reg("d0") ULONG n, __reg("a1") OsInterrupt *i) = "\tjsr\t-168(a6)";
void  __os_RemIntServer(__reg("a6") void *, __reg("d0") ULONG n, __reg("a1") OsInterrupt *i) = "\tjsr\t-174(a6)";
void *__os_AllocMem(__reg("a6") void *, __reg("d0") ULONG size, __reg("d1") ULONG req) = "\tjsr\t-198(a6)";
void  __os_FreeMem(__reg("a6") void *, __reg("a1") void *p, __reg("d0") ULONG size) = "\tjsr\t-210(a6)";
void  __os_CloseLibrary(__reg("a6") void *, __reg("a1") void *lib) = "\tjsr\t-414(a6)";
void *__os_OpenLibrary(__reg("a6") void *, __reg("a1") const char *name, __reg("d0") ULONG ver) = "\tjsr\t-552(a6)";
void  __os_LoadView(__reg("a6") void *, __reg("a1") void *view) = "\tjsr\t-222(a6)";
void  __os_WaitBlit(__reg("a6") void *) = "\tjsr\t-228(a6)";
void  __os_WaitTOF(__reg("a6") void *) = "\tjsr\t-270(a6)";
void  __os_OwnBlitter(__reg("a6") void *) = "\tjsr\t-456(a6)";
void  __os_DisownBlitter(__reg("a6") void *) = "\tjsr\t-462(a6)";
#else   /* host compilers: plain prototypes, for syntax checks only */
void  __os_Forbid(void *);
void  __os_Permit(void *);
void  __os_AddIntServer(void *, ULONG, OsInterrupt *);
void  __os_RemIntServer(void *, ULONG, OsInterrupt *);
void *__os_AllocMem(void *, ULONG, ULONG);
void  __os_FreeMem(void *, void *, ULONG);
void  __os_CloseLibrary(void *, void *);
void *__os_OpenLibrary(void *, const char *, ULONG);
void  __os_LoadView(void *, void *);
void  __os_WaitBlit(void *);
void  __os_WaitTOF(void *);
void  __os_OwnBlitter(void *);
void  __os_DisownBlitter(void *);
#endif

#endif

/* ---- sys.c ---- */
volatile ULONG sys_frame_count;
void (*sys_vbl_hook)(void);
volatile UBYTE key_state[128];
volatile UBYTE key_pressed[128];

static void *gfxbase;
static void *oldview;
static UWORD olddma, oldadk;
static OsInterrupt vbl_int, kbd_int;

#define SYS_MAX_ALLOCS 32
static void *allocs[SYS_MAX_ALLOCS];
static ULONG alloc_size[SYS_MAX_ALLOCS];

/* exec interrupt servers: vbcc __amigainterrupt saves registers and
   returns with the Z flag set from d0 (0 = let other servers run). */
#ifdef __VBCC__
#define SYS_ISR __amigainterrupt
#else
#define SYS_ISR
#endif

static SYS_ISR int vbl_server(void)
{
    sys_frame_count++;
    if (sys_vbl_hook)
        sys_vbl_hook();
    return 0;
}

static SYS_ISR int kbd_server(void)
{
    volatile UBYTE *icr = (volatile UBYTE *)0xbfed01;
    volatile UBYTE *sdr = (volatile UBYTE *)0xbfec01;
    volatile UBYTE *cra = (volatile UBYTE *)0xbfee01;
    UBYTE code, v, nv, n = 3;

    if (!(*icr & 0x08))                   /* reading ICR clears it */
        return 0;
    code = *sdr;
    *cra |= 0x40;                         /* handshake: SP as output, low */
    code = (UBYTE)~code;
    code = (UBYTE)((code >> 1) | (code << 7));   /* bit 7 = key released */
    key_state[code & 0x7f] = (UBYTE)!(code & 0x80);
    if (!(code & 0x80))
        key_pressed[code & 0x7f] = 1;    /* latched: short taps aren't lost */

    v = (UBYTE)(REGW(VHPOSR) >> 8);       /* hold ~3 raster lines (85 us) */
    while (n) {
        nv = (UBYTE)(REGW(VHPOSR) >> 8);
        if (nv != v) { v = nv; n--; }
    }
    *cra &= (UBYTE)~0x40;
    return 0;
}

BOOL sys_init(void)
{
    void *sysbase = OS_SYSBASE;

    gfxbase = __os_OpenLibrary(sysbase, "graphics.library", 0);
    if (!gfxbase)
        return 0;

    oldview = *(void **)((UBYTE *)gfxbase + 34);     /* GfxBase->ActiView */
    __os_LoadView(gfxbase, NULL);
    __os_WaitTOF(gfxbase);
    __os_WaitTOF(gfxbase);
    __os_OwnBlitter(gfxbase);
    __os_WaitBlit(gfxbase);

    vbl_int.type = 2; vbl_int.pri = 0;   vbl_int.name = "a500lib vbl";
    vbl_int.code = (void *)vbl_server;
    kbd_int.type = 2; kbd_int.pri = 127; kbd_int.name = "a500lib kbd";
    kbd_int.code = (void *)kbd_server;
    __os_AddIntServer(sysbase, INTB_VERTB, &vbl_int);
    __os_AddIntServer(sysbase, INTB_PORTS, &kbd_int);

    __os_Forbid(sysbase);
    olddma = REGW(DMACONR);
    oldadk = REGW(0x010);                /* ADKCONR */
    sys_wait_line(303);
    REGW(DMACON) = 0x7fff & ~DMAF_MASTER;  /* all channels off, master stays */
    REGW(DMACON) = DMAF_SETCLR | DMAF_MASTER;
    return 1;
}

void sys_exit(void)
{
    void *sysbase = OS_SYSBASE;
    UWORD i;

    if (!gfxbase)
        return;
    sys_wait_line(303);
    REGW(DMACON) = 0x7fff;
    REGW(ADKCON) = 0x7fff;
    REGW(DMACON) = (UWORD)(DMAF_SETCLR | olddma);
    REGW(ADKCON) = (UWORD)(0x8000 | oldadk);
    REGL(COP1LC) = *(ULONG *)((UBYTE *)gfxbase + 38);  /* GfxBase->copinit */
    REGW(COPJMP1) = 0;
    __os_Permit(sysbase);

    __os_RemIntServer(sysbase, INTB_PORTS, &kbd_int);
    __os_RemIntServer(sysbase, INTB_VERTB, &vbl_int);

    __os_WaitBlit(gfxbase);
    __os_DisownBlitter(gfxbase);
    __os_LoadView(gfxbase, oldview);
    __os_WaitTOF(gfxbase);
    __os_WaitTOF(gfxbase);
    __os_CloseLibrary(sysbase, gfxbase);
    gfxbase = NULL;

    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (allocs[i]) {
            __os_FreeMem(sysbase, allocs[i], alloc_size[i]);
            allocs[i] = NULL;
        }
    }
}

void *sys_alloc_chip(ULONG bytes)
{
    UWORD i;
    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (!allocs[i]) {
            void *p = __os_AllocMem(OS_SYSBASE, bytes, MEMF_CHIP | MEMF_CLEAR);
            if (p) { allocs[i] = p; alloc_size[i] = bytes; }
            return p;
        }
    }
    return NULL;
}

void sys_wait_vbl(void)
{
    ULONG f = sys_frame_count;
    while (sys_frame_count == f)
        ;
}

void sys_wait_line(UWORD line)
{
    while (((REGL(VPOSR) >> 8) & 0x1ff) != line)
        ;
}

static UWORD rnd = 0xace1;

void sys_srand(UWORD seed) { rnd = seed ? seed : 0xace1; }

UWORD sys_rand(void)
{
    rnd ^= (UWORD)(rnd << 7);
    rnd ^= (UWORD)(rnd >> 9);
    rnd ^= (UWORD)(rnd << 8);
    return rnd;
}

/* ---- copper.c ---- */
static UWORD *cp;
static BOOL past255;

void cop_begin(UWORD *chipbuf)
{
    cp = chipbuf;
    past255 = 0;
}

void cop_move(UWORD reg, UWORD val)
{
    *cp++ = reg;
    *cp++ = val;
}

void cop_wait(UWORD y, UWORD x)
{
    if (y > 255 && !past255) {           /* wait for end of line 255 first */
        *cp++ = 0xffdf;
        *cp++ = 0xfffe;
        past255 = 1;
    }
    *cp++ = (UWORD)(((y & 0xff) << 8) | (x & 0xfe) | 1);
    *cp++ = 0xfffe;
}

void cop_end(void)
{
    *cp++ = 0xffff;
    *cp++ = 0xfffe;
}

UWORD *cop_pos(void) { return cp; }

void cop_start(UWORD *list)
{
    REGL(COP1LC) = (ULONG)list;
    REGW(COPJMP1) = 0;
    REGW(DMACON) = DMAF_SETCLR | DMAF_MASTER | DMAF_COPPER;
}

/* ---- display.c ---- */
#define COP_WORDS 1024

static __chip UWORD coplist[COP_WORDS];
static __chip UWORD null_sprite[4];

static UWORD *cop_bplcon1, *cop_mod, *cop_bpl, *cop_spr, *cop_user;
static UWORD disp_flags;

void bm_init(Bitmap *bm, void *chipmem, UWORD w, UWORD h, UWORD depth)
{
    bm->data  = (UBYTE *)chipmem;
    bm->w     = w;
    bm->h     = h;
    bm->depth = depth;
    bm->bpr   = (UWORD)(((w + 15) >> 4) * 2);
}

UBYTE *bm_row(const Bitmap *bm, UWORD y, UWORD plane)
{
    return bm->data + (ULONG)y * bm->bpr * bm->depth + (ULONG)plane * bm->bpr;
}

void bm_plot(Bitmap *bm, WORD x, WORD y, UBYTE color)
{
    UWORD p;
    UBYTE bit;
    UBYTE *b;
    if (x < 0 || y < 0 || x >= (WORD)bm->w || y >= (WORD)bm->h)
        return;
    bit = (UBYTE)(0x80 >> (x & 7));
    b = bm_row(bm, (UWORD)y, 0) + (x >> 3);
    for (p = 0; p < bm->depth; p++, b += bm->bpr) {
        if (color & (1 << p)) *b |= bit;
        else                  *b &= (UBYTE)~bit;
    }
}

void display_init(const Bitmap *bm, UWORD flags)
{
    UWORD i;
    disp_flags = flags;

    cop_begin(coplist);
    cop_move(DIWSTRT, 0x2c81);
    cop_move(DIWSTOP, 0x2cc1);
    cop_move(DDFSTRT, (flags & DISPLAY_HSCROLL) ? 0x0030 : 0x0038);
    cop_move(DDFSTOP, 0x00d0);
    cop_move(BPLCON0, (UWORD)((bm->depth << 12) | 0x0200));
    cop_bplcon1 = cop_pos() + 1;
    cop_move(BPLCON1, 0);
    cop_move(BPLCON2, 0x0024);           /* sprites in front of playfield */
    cop_mod = cop_pos() + 1;
    cop_move(BPL1MOD, 0);
    cop_move(BPL2MOD, 0);
    cop_bpl = cop_pos();
    for (i = 0; i < bm->depth; i++) {
        cop_move((UWORD)(BPL1PTH + i * 4), 0);
        cop_move((UWORD)(BPL1PTH + i * 4 + 2), 0);
    }
    cop_spr = cop_pos();
    for (i = 0; i < 8; i++) {
        cop_move((UWORD)(SPR0PTH + i * 4), (UWORD)((ULONG)null_sprite >> 16));
        cop_move((UWORD)(SPR0PTH + i * 4 + 2), (UWORD)(ULONG)null_sprite);
    }
    cop_user = cop_pos();
    cop_end();

    display_show(bm, 0, 0);
    cop_start(coplist);
}

void display_on(void)
{
    REGW(DMACON) = DMAF_SETCLR | DMAF_MASTER | DMAF_RASTER | DMAF_COPPER |
                   DMAF_SPRITE | DMAF_BLITTER;
}

void display_show(const Bitmap *bm, UWORD x, UWORD y)
{
    UWORD i, fetch, delay = 0;
    LONG  word;
    ULONG p;

    if (disp_flags & DISPLAY_HSCROLL) {
        /* one extra word is fetched left of the window; shift it in */
        fetch = 42;
        if (x & 15) {
            word  = x >> 4;
            delay = (UWORD)(16 - (x & 15));
        } else {
            word  = (LONG)(x >> 4) - 1;
        }
    } else {
        fetch = 40;
        word  = x >> 4;
    }

    p = (ULONG)bm->data + (ULONG)y * bm->bpr * bm->depth + word * 2;
    *cop_bplcon1 = (UWORD)(delay | (delay << 4));
    cop_mod[0] = cop_mod[2] = (UWORD)(bm->bpr * bm->depth - fetch);
    for (i = 0; i < bm->depth; i++, p += bm->bpr) {
        cop_bpl[i * 4 + 1] = (UWORD)(p >> 16);
        cop_bpl[i * 4 + 3] = (UWORD)p;
    }
}

void pal_set(UWORD first, const UWORD *rgb4, UWORD count)
{
    UWORD i;
    for (i = 0; i < count; i++)
        REGW(COLOR00 + (first + i) * 2) = rgb4[i];
}

void display_set_sprite_ptr(UWORD n, const UWORD *chipdata)
{
    ULONG p = (ULONG)(chipdata ? chipdata : null_sprite);
    cop_spr[n * 4 + 1] = (UWORD)(p >> 16);
    cop_spr[n * 4 + 3] = (UWORD)p;
}

UWORD *display_cop_user(void) { return cop_user; }

/* ---- blit.c ---- */
void blit_wait(void)
{
    (void)REGW(DMACONR);                 /* early Agnus: first read can be wrong */
    while (REGW(DMACONR) & DMAF_BBUSY)
        ;
}

static UBYTE *bm_addr(const Bitmap *bm, UWORD x, UWORD y)
{
    return bm->data + (ULONG)y * bm->bpr * bm->depth + ((x >> 4) << 1);
}

void blit_clear(Bitmap *dst, UWORD x, UWORD y, UWORD w, UWORD h)
{
    UWORD words = (UWORD)(((x + w + 15) >> 4) - (x >> 4));
    UWORD rows  = (UWORD)(h * dst->depth);   /* OCS: rows <= 1024 */

    blit_wait();
    REGW(BLTCON0) = 0x0100;                  /* D only, D = 0 */
    REGW(BLTCON1) = 0;
    REGW(BLTDMOD) = (UWORD)(dst->bpr - words * 2);
    REGL(BLTDPT)  = (ULONG)bm_addr(dst, x, y);
    REGW(BLTSIZE) = (UWORD)((rows << 6) | words);
}

void blit_copy(const Bitmap *src, UWORD sx, UWORD sy,
               Bitmap *dst, UWORD dx, UWORD dy, UWORD w, UWORD h)
{
    UWORD words = (UWORD)(((dx + w + 15) >> 4) - (dx >> 4));
    UWORD rows  = (UWORD)(h * dst->depth);

    blit_wait();
    REGW(BLTCON0) = 0x09f0;                  /* A -> D */
    REGW(BLTCON1) = 0;
    REGW(BLTAFWM) = 0xffff;
    REGW(BLTALWM) = 0xffff;
    REGW(BLTAMOD) = (UWORD)(src->bpr - words * 2);
    REGW(BLTDMOD) = (UWORD)(dst->bpr - words * 2);
    REGL(BLTAPT)  = (ULONG)bm_addr(src, sx, sy);
    REGL(BLTDPT)  = (ULONG)bm_addr(dst, dx, dy);
    REGW(BLTSIZE) = (UWORD)((rows << 6) | words);
}

static BOOL bob_inside(const Bitmap *dst, const Bob *bob, WORD x, WORD y)
{
    UWORD words = (UWORD)((bob->w >> 4) + 1);
    if (x < 0 || y < 0) return 0;
    if ((x >> 4) + words > (dst->bpr >> 1)) return 0;
    if (y + bob->h > dst->h) return 0;
    return 1;
}

void blit_bob(Bitmap *dst, const Bob *bob, WORD x, WORD y)
{
    UWORD shift, words, rows;
    ULONG d;

    if (!bob_inside(dst, bob, x, y))
        return;
    shift = (UWORD)(x & 15);
    words = (UWORD)((bob->w >> 4) + 1);      /* one extra word for the shift */
    rows  = (UWORD)(bob->h * bob->depth);
    d     = (ULONG)bm_addr(dst, (UWORD)x, (UWORD)y);

    blit_wait();
    REGW(BLTCON0) = (UWORD)((shift << 12) | 0x0fca);   /* ABCD, D = AB + !AC */
    REGW(BLTCON1) = (UWORD)(shift << 12);
    REGW(BLTAFWM) = 0xffff;
    REGW(BLTALWM) = 0x0000;                  /* masks out the extra word */
    REGW(BLTAMOD) = (UWORD)-2;
    REGW(BLTBMOD) = (UWORD)-2;
    REGW(BLTCMOD) = (UWORD)(dst->bpr - words * 2);
    REGW(BLTDMOD) = (UWORD)(dst->bpr - words * 2);
    REGL(BLTAPT)  = (ULONG)bob->mask;
    REGL(BLTBPT)  = (ULONG)bob->img;
    REGL(BLTCPT)  = d;
    REGL(BLTDPT)  = d;
    REGW(BLTSIZE) = (UWORD)((rows << 6) | words);
}

void blit_restore(const Bitmap *bg, Bitmap *dst, const Bob *bob, WORD x, WORD y)
{
    UWORD ax;
    if (!bob_inside(dst, bob, x, y))
        return;
    ax = (UWORD)(x & ~15);
    blit_copy(bg, ax, (UWORD)y, dst, ax, (UWORD)y, (UWORD)(bob->w + 16), bob->h);
}

void bob_make_mask(const UWORD *img, UWORD *mask, UWORD w, UWORD h, UWORD depth)
{
    UWORD wpr = (UWORD)(w >> 4), y, x, p;
    for (y = 0; y < h; y++) {
        const UWORD *row = img + (ULONG)y * wpr * depth;
        UWORD *mrow = mask + (ULONG)y * wpr * depth;
        for (x = 0; x < wpr; x++) {
            UWORD m = 0;
            for (p = 0; p < depth; p++) m |= row[p * wpr + x];
            for (p = 0; p < depth; p++) mrow[p * wpr + x] = m;
        }
    }
}

/* ---- sprite.c ---- */
static __chip UWORD chanbuf[2][8][SPR_CHAN_WORDS];
static VSprite *mux_list[SPR_MAX_VSPRITES];
static UWORD mux_count;
static UBYTE ch_first = 0, ch_count = 8;
static UWORD mux_frame;

void vspr_init(VSprite *vs, const UWORD *data, UWORD h)
{
    vs->data = data;
    vs->x = vs->y = 0;
    vs->h = h;
    vs->visible = 1;
    vs->channel = SPR_NONE;
}

void spr_mux_init(UBYTE first, UBYTE n)
{
    UWORD c;
    for (c = 0; c < 8; c++)
        display_set_sprite_ptr(c, NULL);
    ch_first = first;
    ch_count = n;
    mux_count = 0;
}

BOOL spr_mux_add(VSprite *vs)
{
    if (mux_count >= SPR_MAX_VSPRITES)
        return 0;
    mux_list[mux_count++] = vs;
    return 1;
}

void spr_mux_remove(VSprite *vs)
{
    UWORD i;
    for (i = 0; i < mux_count; i++) {
        if (mux_list[i] == vs) {
            for (; i + 1 < mux_count; i++) mux_list[i] = mux_list[i + 1];
            mux_count--;
            vs->channel = SPR_NONE;
            return;
        }
    }
}

UWORD spr_mux_update(void)
{
    UWORD *wp[8];
    WORD   last_stop[8];
    UWORD  set = mux_frame & 1, i, j, c, dropped = 0;
    UWORD  ch_end = (UWORD)(ch_first + ch_count);

    mux_frame++;

    /* insertion sort by y; the order barely changes between frames */
    for (i = 1; i < mux_count; i++) {
        VSprite *v = mux_list[i];
        j = i;
        while (j > 0 && mux_list[j - 1]->y > v->y) {
            mux_list[j] = mux_list[j - 1];
            j--;
        }
        mux_list[j] = v;
    }

    for (c = 0; c < 8; c++) {
        wp[c] = chanbuf[set][c];
        last_stop[c] = -2;
    }

    for (i = 0; i < mux_count; i++) {
        VSprite *v = mux_list[i];
        const UWORD *d = v->data;
        WORD  y = v->y, h = (WORD)v->h;
        UWORD vstart, vstop, hstart, n;

        v->channel = SPR_NONE;
        if (!v->visible) continue;

        if (y < 0) { d += (-y) * 2; h += y; y = 0; }      /* clip top */
        if (y + h > SCREEN_H) h = SCREEN_H - y;            /* clip bottom */
        if (h <= 0 || v->x <= -16 || v->x >= SCREEN_W) continue;

        for (c = ch_first; c < ch_end; c++) {
            if (y > last_stop[c] &&
                wp[c] + 2 + h * 2 + 2 <= chanbuf[set][c] + SPR_CHAN_WORDS)
                break;
        }
        if (c == ch_end) { dropped++; continue; }

        vstart = (UWORD)(y + 0x2c);
        vstop  = (UWORD)(vstart + h);
        hstart = (UWORD)(v->x + 128);
        *wp[c]++ = (UWORD)(((vstart & 0xff) << 8) | ((hstart >> 1) & 0xff));
        *wp[c]++ = (UWORD)(((vstop & 0xff) << 8) | ((vstart >> 6) & 4) |
                           ((vstop >> 7) & 2) | (hstart & 1));
        for (n = (UWORD)(h * 2); n; n--)
            *wp[c]++ = *d++;

        last_stop[c] = (WORD)(y + h);
        v->channel = (UBYTE)c;
    }

    for (c = ch_first; c < ch_end; c++) {
        *wp[c]++ = 0;
        *wp[c]++ = 0;
        display_set_sprite_ptr(c, chanbuf[set][c]);
    }
    return dropped;
}

/* ---- collide.c ---- */
BOOL rect_overlap(const Rect *a, const Rect *b)
{
    return a->x < b->x + b->w && b->x < a->x + a->w &&
           a->y < b->y + b->h && b->y < a->y + a->h;
}

BOOL rect_contains(const Rect *r, WORD x, WORD y)
{
    return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

BOOL vspr_collide(const VSprite *a, const VSprite *b)
{
    WORD dx, y, y0, y1;

    if (!a->visible || !b->visible) return 0;
    dx = (WORD)(b->x - a->x);
    if (dx >= 16 || dx <= -16) return 0;
    y0 = a->y > b->y ? a->y : b->y;
    y1 = (WORD)(a->y + a->h < b->y + b->h ? a->y + a->h : b->y + b->h);

    for (y = y0; y < y1; y++) {
        const UWORD *ra = a->data + (y - a->y) * 2;
        const UWORD *rb = b->data + (y - b->y) * 2;
        ULONG ma = (ULONG)(ra[0] | ra[1]) << 16;
        ULONG mb = (ULONG)(rb[0] | rb[1]) << 16;
        if (dx >= 0) mb >>= dx;
        else         ma >>= -dx;
        if (ma & mb) return 1;
    }
    return 0;
}

BOOL vspr_rect(const VSprite *a, const Rect *r)
{
    Rect ra;
    if (!a->visible) return 0;
    ra.x = a->x; ra.y = a->y; ra.w = 16; ra.h = (WORD)a->h;
    return rect_overlap(&ra, r);
}

WORD vspr_collide_any(const VSprite *a, VSprite *const *list, UWORD n)
{
    UWORD i;
    for (i = 0; i < n; i++)
        if (list[i] != a && vspr_collide(a, list[i]))
            return (WORD)i;
    return -1;
}

void coll_hw_setup(UWORD clxcon) { REGW(CLXCON) = clxcon; }

UWORD coll_hw_read(void) { return REGW(CLXDAT); }

/* ---- tilemap.c ---- */
void tilemap_init(Tilemap *tm, const Bitmap *tiles, UBYTE *map, UWORD w, UWORD h)
{
    tm->tiles = tiles;
    tm->map = map;
    tm->w = w;
    tm->h = h;
}

UBYTE tilemap_get(const Tilemap *tm, WORD tx, WORD ty)
{
    if (tx < 0 || ty < 0 || tx >= (WORD)tm->w || ty >= (WORD)tm->h)
        return 0;
    return tm->map[(UWORD)ty * tm->w + (UWORD)tx];
}

void tilemap_set(Tilemap *tm, UWORD tx, UWORD ty, UBYTE tile)
{
    if (tx < tm->w && ty < tm->h)
        tm->map[ty * tm->w + tx] = tile;
}

void tilemap_draw_tile(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty,
                       UWORD dx, UWORD dy)
{
    UBYTE t = tilemap_get(tm, (WORD)tx, (WORD)ty);
    blit_copy(tm->tiles, 0, (UWORD)(t * TILE_SIZE), dst, dx, dy,
              TILE_SIZE, TILE_SIZE);
}

void tilemap_draw(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty,
                  UWORD tw, UWORD th)
{
    UWORD x, y;
    for (y = ty; y < ty + th; y++)
        for (x = tx; x < tx + tw; x++)
            tilemap_draw_tile(tm, dst, x, y, (UWORD)(x * TILE_SIZE),
                              (UWORD)(y * TILE_SIZE));
}

UBYTE tilemap_at_pixel(const Tilemap *tm, WORD px, WORD py)
{
    if (px < 0 || py < 0) return 0;
    return tilemap_get(tm, (WORD)(px >> 4), (WORD)(py >> 4));
}

BOOL tilemap_rect_solid(const Tilemap *tm, WORD x, WORD y, WORD w, WORD h,
                        UBYTE solid_from)
{
    WORD tx, ty;
    WORD tx0 = (WORD)(x >> 4), tx1 = (WORD)((x + w - 1) >> 4);
    WORD ty0 = (WORD)(y >> 4), ty1 = (WORD)((y + h - 1) >> 4);
    for (ty = ty0; ty <= ty1; ty++)
        for (tx = tx0; tx <= tx1; tx++)
            if (tilemap_get(tm, tx, ty) >= solid_from)
                return 1;
    return 0;
}

/* ---- input.c ---- */
UWORD joy_read(UBYTE port)
{
    UWORD d = port ? REGW(JOY1DAT) : REGW(JOY0DAT);
    UWORD r = 0;
    if (d & 0x0002) r |= JOY_RIGHT;
    if (d & 0x0200) r |= JOY_LEFT;
    if (((d >> 1) ^ d) & 0x0001) r |= JOY_DOWN;
    if (((d >> 1) ^ d) & 0x0100) r |= JOY_UP;
    if (!(CIAA_PRA & (port ? 0x80 : 0x40))) r |= JOY_FIRE;
    return r;
}

BOOL mouse_left(void) { return !(CIAA_PRA & 0x40); }

BOOL key_down(UBYTE rawkey) { return key_state[rawkey & 0x7f]; }

BOOL key_hit(UBYTE rawkey)
{
    UBYTE k = (UBYTE)(rawkey & 0x7f);
    if (!key_pressed[k])
        return 0;
    key_pressed[k] = 0;
    return 1;
}

/* ---- audio.c ---- */
#define AUD_LC(c)  (0x0a0 + (c) * 0x10)
#define AUD_LEN(c) (0x0a4 + (c) * 0x10)
#define AUD_PER(c) (0x0a6 + (c) * 0x10)
#define AUD_VOL(c) (0x0a8 + (c) * 0x10)

static __chip BYTE silence[4];

static void aud_wait_lines(UWORD n)
{
    UBYTE v = (UBYTE)(REGW(VHPOSR) >> 8);
    while (n) {
        UBYTE nv = (UBYTE)(REGW(VHPOSR) >> 8);
        if (nv != v) { v = nv; n--; }
    }
}

static void aud_start(UBYTE ch, const BYTE *sample, UWORD len, UWORD period,
                  UBYTE volume, BOOL loop)
{
    ch &= 3;
    REGW(DMACON) = (UWORD)(1 << ch);          /* stop channel */
    aud_wait_lines(2);
    REGL(AUD_LC(ch))  = (ULONG)sample;
    REGW(AUD_LEN(ch)) = len;
    REGW(AUD_PER(ch)) = period;
    REGW(AUD_VOL(ch)) = volume;
    REGW(DMACON) = (UWORD)(DMAF_SETCLR | (1 << ch));
    if (!loop) {
        /* Paula has latched the sample; queue silence to play after it */
        aud_wait_lines(2);
        REGL(AUD_LC(ch))  = (ULONG)silence;
        REGW(AUD_LEN(ch)) = 1;
    }
}

void sfx_play(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume)
{
    aud_start(ch, sample, len_words, period, volume, 0);
}

void sfx_loop(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume)
{
    aud_start(ch, sample, len_words, period, volume, 1);
}

void sfx_stop(UBYTE ch)
{
    ch &= 3;
    REGW(DMACON) = (UWORD)(1 << ch);
    REGW(AUD_VOL(ch)) = 0;
}

void sfx_volume(UBYTE ch, UBYTE volume) { REGW(AUD_VOL(ch & 3)) = volume; }

#endif /* A500LIB_IMPLEMENTATION */
