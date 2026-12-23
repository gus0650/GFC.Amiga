/* gfc.h 0.1.1 - GFC.Amiga: single-header Amiga 500 (OCS) game library for vbcc
 *
 * GENERATED from engine/ by tools/amalgamate.py - edit the files in engine/.
 *
 * In exactly ONE .c file:
 *     #define GFC_IMPLEMENTATION
 *     #include "gfc.h"
 * Everywhere else just #include "gfc.h".
 */
#ifndef GFC_H
#define GFC_H
#define GFC_VERSION "0.1.1"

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
#define POTGO    0x034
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
#define COP2LC   0x084
#define COPJMP1  0x088
#define COPJMP2  0x08a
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
#define DMAF_BZERO   0x2000   /* DMACONR: the last blit was all zero */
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

/* lowres display: 320 wide; 256 lines on PAL, 200 on NTSC (set by sys_init) */
#define SCREEN_W 320
extern UWORD display_height;
#define SCREEN_H display_height

/* 16 x 16 = 32 bit, one 68000 instruction. For addresses use this instead of
   (ULONG)a * b: the 68000 has no 32 bit multiplication, vbcc builds it from
   three of these plus additions. */
#ifdef __VBCC__
ULONG __mul16(__reg("d0") UWORD a, __reg("d1") UWORD b) = "\tmulu.w\td1,d0";
#define mul16(a, b) __mul16((UWORD)(a), (UWORD)(b))
/* the same with sign, and 32 bit / 16 bit = 16 bit. The quotient must fit. */
LONG __smul16(__reg("d0") WORD a, __reg("d1") WORD b) = "\tmuls.w\td1,d0";
WORD __sdiv16(__reg("d0") LONG a, __reg("d1") WORD b) = "\tdivs.w\td1,d0";
#define smul16(a, b) __smul16((WORD)(a), (WORD)(b))
#define sdiv16(a, b) __sdiv16((LONG)(a), (WORD)(b))
#else
#define mul16(a, b) ((ULONG)(UWORD)(a) * (UWORD)(b))
#define smul16(a, b) ((LONG)(WORD)(a) * (WORD)(b))
#define sdiv16(a, b) ((WORD)((LONG)(a) / (WORD)(b)))
#endif

#endif

/* ---- sys.h ---- */
/* sys.h - take over / give back the machine, frame sync, memory, random */
#ifndef SYS_H
#define SYS_H

/* Call sys_init() first and sys_exit() before main() returns.
   sys_init() returns 0 if graphics.library can't be opened. */
BOOL  sys_init(void);
void  sys_exit(void);

/* Hand the machine back to AmigaOS for a moment (disk access, DOS) and
   take it again. The display keeps running. The file functions do this
   for you, so you rarely need these. Calls may not be nested. */
void  sys_os_resume(void);
void  sys_os_pause(void);
BOOL  sys_is_taken(void);                 /* between sys_init and sys_exit */
void *sys_dosbase(void);          /* dos.library base for your own OS calls; opened on first use */

/* PAL or NTSC machine, from graphics.library (valid after sys_init):
     if (sys_is_pal()) ...       SCREEN_H: 256 on PAL, 200 on NTSC
     sys_frame_rate()            50 on PAL, 60 on NTSC (frames per second) */
BOOL  sys_is_pal(void);
BOOL  sys_is_ntsc(void);
UWORD sys_frame_rate(void);

extern volatile ULONG sys_frame_count;    /* +1 every vertical blank */
extern void (*sys_vbl_hook)(void);        /* optional, runs in the VBL interrupt */
extern volatile UBYTE key_state[128];     /* 1 = raw key held (see input.h) */
extern volatile UBYTE key_pressed[128];   /* set on key down, cleared by key_hit() */

void  sys_wait_vbl(void);                 /* wait for the next vertical blank */
void  sys_wait_line(UWORD line);          /* wait for raster line 0..312 */

/* Memory. Works before sys_init() too. Everything still allocated is
   freed by sys_exit(). Returns NULL when out of memory. */
#define MEM_ANY  0
#define MEM_CHIP 1
void *sys_alloc(ULONG bytes, UWORD where);   /* cleared */
void *sys_alloc_chip(ULONG bytes);           /* = sys_alloc(bytes, MEM_CHIP) */
void  sys_free(void *p);

UWORD sys_rand(void);                     /* 16-bit xorshift */
void  sys_srand(UWORD seed);
#endif

/* ---- file.h ---- */
/* file.h - load and save files with AmigaDOS. Works before sys_init() and during
   the game: while the machine is taken over, each call hands it back to
   the OS for the duration of the load (the display keeps running, but
   the game loop stops until the load is done). */
#ifndef FILE_H
#define FILE_H

LONG  file_size(const char *name);                       /* -1 if missing */

/* Load a whole file into new memory (MEM_ANY or MEM_CHIP, see sys.h).
   size may be NULL. Returns NULL on error. Free with sys_free(). */
void *file_load(const char *name, ULONG *size, UWORD where);

/* Read up to max bytes into buf. Returns bytes read or -1. */
LONG  file_read(const char *name, void *buf, ULONG max);

/* Write size bytes from data to a new file (replaces an existing one).
   Returns 0 on error, e.g. a write-protected floppy or a full disk. */
BOOL  file_save(const char *name, const void *data, ULONG size);

/* Data files live in a "data" drawer next to the program:
   iff_load(DATA_PATH("tiles.iff"), ...). All file names are relative to the
   current directory. That is the program's own drawer when it is started
   from its icon or by the startup-sequence of the ADF/HDF images; in the
   shell, cd there first. Works on every Kickstart (PROGDIR: needs 2.0). */
#define DATA_PATH(f) "data/" f
#endif

/* ---- copper.h ---- */
/* copper.h - build copper lists in chip memory */
#ifndef COPPER_H
#define COPPER_H

void   cop_begin(UWORD *chipbuf);          /* start writing at chipbuf */
void   cop_move(UWORD reg, UWORD val);     /* MOVE val -> custom register */
void   cop_wait(UWORD y, UWORD x);         /* WAIT for raster y (0..312), x (0..226) */
void   cop_end(void);                      /* end of list */
void   cop_jump(const UWORD *list);        /* go on in another list, instead of cop_end() */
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
    UWORD  w, h, depth;          /* depth 1-6 */
    UWORD  bpr;                  /* bytes per row of ONE plane */
    UWORD  flags;                /* BM_HAM / BM_EHB, set by iff_load from the picture */
} Bitmap;

#define BM_HAM 0x0800
#define BM_EHB 0x0080

#define BM_BYTES(w, h, d) ((((w) + 15) >> 4) * 2UL * (h) * (d))

void   bm_init(Bitmap *bm, void *chipmem, UWORD w, UWORD h, UWORD depth);
void   bm_plot(Bitmap *bm, WORD x, WORD y, UBYTE color);   /* CPU, slow */
UBYTE *bm_row(const Bitmap *bm, UWORD y, UWORD plane);

/* Make a 1-plane mask of a picture (CPU): every pixel that is not colour 0
   is set. mask must be as big as src and have 1 plane. For blit_hit() and
   tilemap_hit(). */
void   bm_make_mask(Bitmap *mask, const Bitmap *src);

/* flags for display_init / display_init_dual */
#define DISPLAY_HSCROLL 1   /* enables fine x scrolling; bitmap must be at least
                               x + 336 wide; costs hardware sprite 7 */
#define DISPLAY_HAM     2   /* 6 planes as Hold-And-Modify (4096 colours) */
#define DISPLAY_EHB     4   /* 6 planes as Extra Half-Brite (64 colours); the
                               default for 6 planes unless the bitmap is BM_HAM */

/* One playfield, 1-6 planes. Builds the copper list and starts it. The
   window is 320 x SCREEN_H (256 PAL / 200 NTSC), or less when the bitmap
   is shorter. */
void   display_init(const Bitmap *bm, UWORD flags);

/* Dual playfield: pf1 (front, colours 0-7) and pf2 (back, colours 8-15),
   each with its own bitmap, depth and scroll position. Depths: pf1 equal
   to pf2 or one more (1+1, 2+1, 2+2, 3+2, 3+3). Colour 0 of each
   playfield is transparent. Returns 0 for an invalid depth pair. */
BOOL   display_init_dual(const Bitmap *pf1, const Bitmap *pf2, UWORD flags);

void   display_on(void);                             /* enable bitplane/sprite/blitter DMA */
void   display_show(const Bitmap *bm, UWORD x, UWORD y);  /* show bm from (x,y) */
/* Dual playfield: show bm in playfield 1 or 2 from (x,y). */
void   display_show_pf(UWORD pf, const Bitmap *bm, UWORD x, UWORD y);
void   pal_set(UWORD first, const UWORD *rgb4, UWORD count);
void   display_set_sprite_ptr(UWORD n, const UWORD *chipdata);  /* NULL = off */

/* Copper effects: returns where the display copper list ends.
   Use: cop_begin(display_cop_user()); cop_wait(...); cop_move(...); cop_end();
   About 900 words are free. */
UWORD *display_cop_user(void);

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

/* A sound with its settings, e.g. from iff_load_sound(). Lengths in words. */
typedef struct {
    BYTE  *data;         /* chip RAM */
    UWORD  len;          /* whole sample */
    UWORD  loop_start;   /* where the loop part starts */
    UWORD  loop_len;     /* 0 = no loop part (one-shot sound) */
    UWORD  period;       /* from the sample rate */
    UBYTE  volume;       /* 0-64 */
    UWORD  rate;         /* samples per second, for information */
} Sound;

/* Play the whole sound once. */
void sound_play(UBYTE ch, const Sound *s);
/* Play it, then repeat the loop part (or the whole sound if it has none)
   until sfx_stop(ch). */
void sound_loop(UBYTE ch, const Sound *s);
void sfx_volume(UBYTE ch, UBYTE volume);
#endif

/* ---- iff.h ---- */
/* iff.h - load IFF ILBM pictures (Deluxe Paint, Personal Paint, GrafX2,
   tools/png2iff.py) into an interleaved chip-RAM Bitmap */
#ifndef IFF_H
#define IFF_H


/* Loads the picture into new chip RAM (free with sys_free(bm->data)).
   palette (may be NULL) receives up to 32 colours as 0xRGB,
   ncolours (may be NULL) how many the file had.
   Supports 1-6 planes, uncompressed or ByteRun1, with or without a
   mask plane (the mask is skipped). A HAM or EHB picture (CAMG chunk)
   sets bm->flags, so display_init shows it in that mode.
   Returns 0 on error. */
BOOL iff_load(const char *name, Bitmap *bm, UWORD *palette, UWORD *ncolours);
/* Load only the palette (CMAP) of an IFF ILBM: a picture, or a palette
   file that has a CMAP but no picture data. palette gets up to 32
   colours as 0xRGB; ncolours (may be NULL) how many. Use it with
   pal_set(0, palette, n). Returns 0 on error or if there is no CMAP. */
BOOL iff_load_palette(const char *name, UWORD *palette, UWORD *ncolours);

/* Load an IFF 8SVX sound into chip RAM (free with sys_free(snd->data)).
   Uncompressed or Fibonacci-delta. For multi-octave instruments only the
   first octave is used. The one-shot part and the loop (repeat) part come
   from the file, as do the sample rate (-> period) and the volume.
   Returns 0 on error. */
BOOL iff_load_sound(const char *name, Sound *snd);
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

/* Pixel-exact collision: does the bob at (x, y) touch a set pixel of mask, a
   bitmap with 1 plane (see bm_make_mask)? The blitter ANDs the two and
   writes nothing. 0 if the bob is not fully inside the mask. */
BOOL blit_hit(const Bob *bob, const Bitmap *mask, WORD x, WORD y);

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
/* Load a map file: raw tile numbers, one byte per tile, row by row, no
   header. The file must be exactly w*h bytes. The map memory is freed by
   sys_exit() (or sys_free(tm->map)). Returns 0 on error. */
BOOL  tilemap_load(Tilemap *tm, const Bitmap *tiles, const char *name,
                   UWORD w, UWORD h);

/* Turn a tile sheet (tiles side by side in rows, e.g. a 320x256 picture
   from iff_load) into the vertical strip a Tilemap uses. count = number
   of tiles to take, 0 = all. Allocates chip RAM for the strip. */
BOOL  tiles_from_sheet(Bitmap *strip, const Bitmap *sheet, UWORD count);

UBYTE tilemap_at_pixel(const Tilemap *tm, WORD px, WORD py);
BOOL  tilemap_rect_solid(const Tilemap *tm, WORD x, WORD y, WORD w, WORD h,
                         UBYTE solid_from);

/* Pixel-exact: does the bob at (x, y) touch the map? mask is the whole map
   drawn with tilemap_draw() and turned into a mask by bm_make_mask(). Tile 0
   must be empty: if the bob covers only tiles 0, there is no blit at all,
   which is much faster than blit_hit(). 0 if not fully inside the mask. */
BOOL tilemap_hit(const Tilemap *tm, const Bob *bob, const Bitmap *mask,
                 WORD x, WORD y);
#endif

/* ---- scroll.h ---- */
/* scroll.h - horizontal scrolling over tile maps wider than the screen.
 *
 * The bitmap holds a ring of SCROLL_COLS tile columns twice side by side
 * (plus a margin). The view moves through it with DISPLAY_HSCROLL and
 * jumps back seamlessly; only map columns entering the view are drawn.
 * Each screen buffer (1 or 2, passed by the game) keeps track of the
 * columns it holds, so double-buffered games work too.
 *
 * Bitmaps: SCROLL_BM_WIDTH wide, at least map height * 16 high, same
 * depth as the tiles. Display with display_init(bm, DISPLAY_HSCROLL).
 * Speed: any, but more than 16 pixels per frame redraws more columns.
 */
#ifndef SCROLL_H
#define SCROLL_H

#define SCROLL_COLS     22                          /* ring size in columns */
#define SCROLL_PERIOD   (SCROLL_COLS * TILE_SIZE)   /* 352 */
#define SCROLL_BM_WIDTH (SCROLL_PERIOD + 336 + 32)  /* 720: 2 rings + bob margin */

typedef struct {
    const Tilemap *tm;
    Bitmap *buf[2];
    UWORD   nbuf;
    WORD    lo[2], hi[2];      /* map columns held per buffer (inclusive), lo > hi = none */
    UWORD   camx;              /* world x of the left screen edge */
    UWORD   maxx;              /* largest camx */
    UWORD   pf;                /* dual playfield: 1 or 2; 0 = single playfield */
} Scroller;

/* bufs: nbuf (1 or 2) bitmaps the game draws into and shows. */
void  scroll_init(Scroller *s, const Tilemap *tm, Bitmap **bufs, UWORD nbuf);

/* Dual playfield: scroll playfield pf (1 or 2) instead of the single one. */
void  scroll_use_playfield(Scroller *s, UWORD pf);

/* Set the camera (clamped to the map). */
void  scroll_set(Scroller *s, WORD camx);

/* Bring buffer b up to date for the camera: draws the columns it misses. */
void  scroll_update(Scroller *s, UWORD b);

/* Show buffer b at the camera position (takes effect next frame). */
void  scroll_show(Scroller *s, UWORD b);

/* Bitmap x in buffer b's bitmap for a world x near the screen (for bobs). */
WORD  scroll_bm_x(const Scroller *s, WORD worldx);

/* Redraw the map tiles under a world rectangle in buffer b, e.g. to erase
   a bob. Only columns the buffer holds are touched. Call before
   scroll_update in the frame. */
void  scroll_redraw_rect(Scroller *s, UWORD b, WORD wx, WORD wy, UWORD w, UWORD h);

/* Mark all buffers as empty (e.g. after loading another level). */
void  scroll_reset(Scroller *s);
#endif

/* ---- text.h ---- */
/* text.h - 8x8 text with the built-in font, drawn by the CPU into any
   interleaved Bitmap. Characters: ASCII 32-95 (space, punctuation,
   digits, A-Z); lower case is drawn as upper case, anything else as a
   space. */
#ifndef TEXT_H
#define TEXT_H

#define TEXT_TRANSPARENT 0xff   /* as bg: draw the letters only */

/* Draw s at (x, y). x is rounded down to a multiple of 8. fg/bg are
   colour numbers; with a bg colour every character cell is filled, so
   new text overwrites old text without clearing first. Stops at the
   right edge of the bitmap. */
void text_draw(Bitmap *bm, UWORD x, UWORD y, const char *s, UBYTE fg, UBYTE bg);

/* Draw value right-aligned in a field of digits characters with leading
   zeros (digits 1-10). Without sprintf. */
void text_number(Bitmap *bm, UWORD x, UWORD y, ULONG value, UWORD digits,
                 UBYTE fg, UBYTE bg);

/* 8x8 glyph bitmap of a character (8 bytes, top row first) */
const UBYTE *text_glyph(char c);
#endif

/* ---- particle.h ---- */
/* particle.h - CPU pixel particles: sparks, explosions, fountains.
   The game owns the pool (an array of Particle). Positions and speeds are
   in 1/16 pixel (PART_FIX). Each drawn pixel remembers the colour under
   it, so part_erase() restores any background exactly; with double
   buffering every buffer keeps its own record (buf 0 or 1). */
#ifndef PARTICLE_H
#define PARTICLE_H

#define PART_FIX 16                    /* 1 pixel = 16 units */

typedef struct {
    WORD  x, y;                        /* position, 1/16 pixel */
    WORD  dx, dy;                      /* speed, 1/16 pixel per frame */
    UWORD life, life0;                 /* frames left (0 = free), at start */
    ULONG at[2];                       /* per buffer: byte offset + 1 of the drawn pixel, 0 = none */
    UBYTE bit[2], old[2];              /* per buffer: pixel bit and the colour that was there */
} Particle;

typedef struct {
    Particle    *p;
    UWORD        max;
    WORD         gravity;              /* added to dy every frame, 1/16 pixel */
    const UBYTE *ramp;                 /* colours from new to old */
    UWORD        nramp;
    WORD         x0, y0, x1, y1;       /* particles outside this box (pixels) die */
} ParticleSys;

void      part_init(ParticleSys *ps, Particle *pool, UWORD max,
                    const UBYTE *ramp, UWORD nramp);
void      part_bounds(ParticleSys *ps, WORD x0, WORD y0, WORD x1, WORD y1);
Particle *part_emit(ParticleSys *ps, WORD x, WORD y, WORD dx, WORD dy, UWORD life);
                                       /* x, y in pixels; NULL if the pool is full */
void      part_burst(ParticleSys *ps, WORD x, WORD y, UWORD count, UWORD speed, UWORD life);
                                       /* count particles in random directions, speed up to
                                          'speed' (1/16 px/frame), life +-25 % */
void      part_update(ParticleSys *ps);              /* move, gravity, age: once per frame */
void      part_erase(ParticleSys *ps, Bitmap *bm, UWORD buf);  /* restore what buf showed */
void      part_draw(ParticleSys *ps, Bitmap *bm, UWORD buf);   /* plot live particles */
UWORD     part_count(const ParticleSys *ps);         /* live particles */
#endif

/* ---- physics.h ---- */
/* physics.h - round objects that move and bounce off each other (circle
   colliders). Positions, speeds and radii are in 1/16 pixel (PHYS_FIX), like
   the particles. Needs no square root and no tables. */
#ifndef PHYSICS_H
#define PHYSICS_H

#define PHYS_FIX   16                  /* 1 pixel = 16 units */
#define PHYS_FIXED 0                   /* mass of an object nothing can move */

typedef struct {
    WORD  x, y;                        /* centre, 1/16 pixel */
    WORD  dx, dy;                      /* speed, 1/16 pixel per frame */
    UWORD r;                           /* radius, 1/16 pixel; two together at most 181 pixels.
                                          0 = this object is not there */
    UWORD mass;                        /* 1-255, or PHYS_FIXED */
} Body;

void phys_move(Body *b);                       /* one frame: add the speed */
BOOL phys_hit(const Body *a, const Body *b);   /* do the circles overlap? */

/* If the circles overlap and move towards each other, they bounce: both get
   their new speeds from the masses (like billiard balls, no speed is lost).
   Returns 1 if they bounced. */
BOOL phys_bounce(Body *a, Body *b);

/* The same for every pair in list[0..n-1], much faster than a loop of your
   own. Once per frame. hit (may be NULL) is called for every pair that
   bounced, a is the one earlier in the list. Returns how many bounced. */
UWORD phys_bounce_all(Body *list, UWORD n, void (*hit)(Body *a, Body *b));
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
#define JOY_FIRE2 0x20          /* 2nd button (pin 9), e.g. Sega pad C */
#define JOY_FIRE3 0x40          /* 3rd button (pin 5), rare on sticks */

UWORD joy_read(UBYTE port);     /* port 1 = joystick port, 0 = mouse port */
BOOL  joy_quit(void);           /* button 2 on the joystick port held for 2 s;
                                   call once per frame, e.g. in the main loop */
BOOL  mouse_left(void);
BOOL  mouse_right(void);
BOOL  mouse_middle(void);

/* mouse position: call mouse_update() once per frame, then read
   mouse_x / mouse_y (kept inside the box, default the whole screen) and
   mouse_dx / mouse_dy (movement since the last update, in mouse counts) */
extern WORD mouse_x, mouse_y, mouse_dx, mouse_dy;
void  mouse_update(void);
void  mouse_set(WORD x, WORD y);
void  mouse_bounds(WORD x0, WORD y0, WORD x1, WORD y1);   /* inclusive */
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

/* ---- menu.h ---- */
/* menu.h - a ready-made menu: title screen, options, level select.
   Draws a list of text entries into a bitmap, moves the selection with the
   joystick (port 2) or the cursor keys, scrolls when the list is longer
   than the visible rows, and returns the chosen entry. */
#ifndef MENU_H
#define MENU_H

#define MENU_CANCEL (-1)

typedef struct {
    const char         *title;        /* drawn above the list; NULL: none */
    const char * const *items;        /* the entries, upper case and digits */
    UWORD               count;        /* number of entries */
    UWORD               x, y;         /* top left of the list, pixels */
    UWORD               rows;         /* visible rows; 0: as many as fit the screen */
    BOOL                numbers;      /* draw "01", "02", ... before each entry */
    UBYTE               fg, sel, dim; /* colours: entries, selected entry and title, numbers */
    UBYTE               bg;           /* background colour behind the text */
} Menu;

/* Shows the menu and waits until an entry is chosen with fire or RETURN
   (returns its index) or the menu is cancelled with ESC or joy_quit()
   (returns MENU_CANCEL). *sel is the entry selected at the start and the
   last one selected at the end; it may be NULL. Runs its own frame loop
   (sys_wait_vbl), so the display must be on. */
WORD menu_run(Bitmap *bm, const Menu *m, UWORD *sel);

/* Building blocks for a menu inside your own frame loop:
   menu_draw() draws title and the visible part of the list,
   menu_step() reads input once and returns the chosen index,
   MENU_CANCEL, or MENU_NONE when nothing was chosen this frame. */
#define MENU_NONE (-2)
typedef struct {
    UWORD sel, first;                 /* selected entry, first visible entry */
    UWORD prev, delay;                /* input state */
} MenuState;

void menu_start(const Menu *m, MenuState *st, UWORD sel);
void menu_draw(Bitmap *bm, const Menu *m, const MenuState *st);
WORD menu_step(Bitmap *bm, const Menu *m, MenuState *st);
#endif

/* ---- aga.h ---- */
/* aga.h - extras of the AGA chips (A1200, A4000): 24-bit colours in the
   copper list and hardware sprites 64 pixels wide. Everything else in the
   library also runs on AGA without this. */
#ifndef AGA_H
#define AGA_H


BOOL aga_present(void);          /* works before sys_init() */

/* Call after sys_init() and before the other functions. From then on all
   hardware sprites are 64 pixels wide: use only aga_spr_...(), not sprite.h
   (vsprites) or display_set_sprite_ptr(). */
void aga_init(void);

/* Copper: set count colours from register first on to 24-bit values 0xRRGGBB.
   Takes count * 4 + 4 words of the list. first + count: up to 32. */
void aga_cop_colors(UWORD first, const ULONG *rgb, UWORD count);

/* A sprite of 64 x h pixels with 3 colours. bm is its picture, 64 pixels wide
   with 2 planes: draw into it with text_draw() and so on, also while it is
   shown. Channel n uses the colours 16 + n / 2 * 4 + (1 to 3). */
typedef struct {
    UWORD *data;
    Bitmap bm;
} AgaSprite;

BOOL aga_spr_init(AgaSprite *s, UWORD h);           /* takes chip RAM; 0 = none left */
void aga_spr_pos(AgaSprite *s, WORD x, WORD y);     /* on the screen */
void aga_spr_show(UWORD channel, const AgaSprite *s);    /* NULL = off */

/* All 8 channels off. Also call it after every display_init...(). */
void aga_spr_clear(void);

#endif

#endif /* GFC_H */

#if defined(GFC_IMPLEMENTATION) && !defined(GFC_IMPLEMENTED)
#define GFC_IMPLEMENTED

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
/* dos.library */
LONG  __os_Open(__reg("a6") void *, __reg("d1") const char *name, __reg("d2") LONG mode) = "\tjsr\t-30(a6)";
void  __os_Close(__reg("a6") void *, __reg("d1") LONG fh) = "\tjsr\t-36(a6)";
LONG  __os_Read(__reg("a6") void *, __reg("d1") LONG fh, __reg("d2") void *buf, __reg("d3") LONG len) = "\tjsr\t-42(a6)";
LONG  __os_Seek(__reg("a6") void *, __reg("d1") LONG fh, __reg("d2") LONG pos, __reg("d3") LONG mode) = "\tjsr\t-66(a6)";
LONG  __os_Write(__reg("a6") void *, __reg("d1") LONG fh, __reg("d2") const void *buf, __reg("d3") LONG len) = "\tjsr\t-48(a6)";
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
LONG  __os_Open(void *, const char *, LONG);
void  __os_Close(void *, LONG);
LONG  __os_Read(void *, LONG, void *, LONG);
LONG  __os_Seek(void *, LONG, LONG, LONG);
LONG  __os_Write(void *, LONG, const void *, LONG);
#endif

#define MODE_OLDFILE       1005
#define MODE_NEWFILE       1006
#define OFFSET_BEGINNING   (-1)
#define OFFSET_END         1


#endif

/* ---- sys.c ---- */
volatile ULONG sys_frame_count;
void (*sys_vbl_hook)(void);
volatile UBYTE key_state[128];
volatile UBYTE key_pressed[128];
UWORD display_height = 256;

static void *gfxbase;
static void *dosbase;
static void *oldview;
static UWORD olddma, oldadk;
static OsInterrupt vbl_int, kbd_int;
static BOOL taken, resumed, ntsc;
static UWORD vblank_line = 303;           /* a line in the lower border */

#define SYS_MAX_ALLOCS 64
static void *allocs[SYS_MAX_ALLOCS];
static ULONG alloc_size[SYS_MAX_ALLOCS];

#define DMAF_DISK 0x0010

/* exec interrupt servers: vbcc __amigainterrupt saves registers and
   returns with the Z flag set from d0 (0 = let other servers run). */
#ifdef __VBCC__
#define SYS_ISR __amigainterrupt
#else
#define SYS_ISR
#endif

/* CIA-A serial register: holds the last key code until the next one comes */
#define KBD_SDR (*(volatile UBYTE *)0xbfec01)
static UBYTE kbd_last;

static void kbd_code(UBYTE raw)
{
    UBYTE code = (UBYTE)~raw;

    kbd_last = raw;
    code = (UBYTE)((code >> 1) | (code << 7));   /* bit 7 = key released */
    key_state[code & 0x7f] = (UBYTE)!(code & 0x80);
    if (!(code & 0x80))
        key_pressed[code & 0x7f] = 1;    /* latched: short taps aren't lost */
}

static SYS_ISR int vbl_server(void)
{
    UBYTE raw = KBD_SDR;

    sys_frame_count++;
    /* On Kickstart 3.1 kbd_server does not see every key: some are handled
       (and acknowledged) by the OS. Their code is still in the register, and
       two codes in a row are never equal. */
    if (raw != kbd_last)
        kbd_code(raw);
    if (sys_vbl_hook)
        sys_vbl_hook();
    return 0;
}

static SYS_ISR int kbd_server(void)
{
    volatile UBYTE *icr = (volatile UBYTE *)0xbfed01;
    volatile UBYTE *cra = (volatile UBYTE *)0xbfee01;
    UBYTE v, nv, n = 3;

    if (!(*icr & 0x08))                   /* reading ICR clears it */
        return 0;
    kbd_code(KBD_SDR);
    *cra |= 0x40;                         /* handshake: SP as output, low */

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
    {
        UWORD dflags = *(UWORD *)((UBYTE *)gfxbase + 206);   /* GfxBase->DisplayFlags */
        ntsc = (dflags & 1) && !(dflags & 4);                /* NTSC = 1, PAL = 4 */
        display_height = ntsc ? 200 : 256;
        vblank_line = ntsc ? 250 : 303;
    }
    __os_LoadView(gfxbase, NULL);
    __os_WaitTOF(gfxbase);
    __os_WaitTOF(gfxbase);
    __os_OwnBlitter(gfxbase);
    __os_WaitBlit(gfxbase);

    vbl_int.type = 2; vbl_int.pri = 0;   vbl_int.name = "gfc vbl";
    vbl_int.code = (void *)vbl_server;
    kbd_int.type = 2; kbd_int.pri = 127; kbd_int.name = "gfc kbd";
    kbd_int.code = (void *)kbd_server;
    kbd_last = KBD_SDR;
    __os_AddIntServer(sysbase, INTB_VERTB, &vbl_int);
    __os_AddIntServer(sysbase, INTB_PORTS, &kbd_int);

    __os_Forbid(sysbase);
    olddma = REGW(DMACONR);
    oldadk = REGW(0x010);                /* ADKCONR */
    sys_wait_line(vblank_line);
    REGW(DMACON) = 0x7fff & ~DMAF_MASTER;  /* all channels off, master stays */
    REGW(DMACON) = DMAF_SETCLR | DMAF_MASTER;
    taken = 1;
    resumed = 0;
    return 1;
}

BOOL sys_is_taken(void) { return taken && !resumed; }

BOOL sys_is_ntsc(void) { return ntsc; }

BOOL sys_is_pal(void) { return !ntsc; }

UWORD sys_frame_rate(void) { return (UWORD)(ntsc ? 60 : 50); }

void sys_os_resume(void)
{
    void *sysbase = OS_SYSBASE;
    if (!taken || resumed)
        return;
    resumed = 1;
    (void)REGW(DMACONR);
    while (REGW(DMACONR) & DMAF_BBUSY)    /* let our last blit finish */
        ;
    REGW(DMACON) = (UWORD)(DMAF_SETCLR | (olddma & DMAF_DISK));
    __os_RemIntServer(sysbase, INTB_PORTS, &kbd_int);  /* OS keyboard + CIA-A timers */
    __os_DisownBlitter(gfxbase);          /* trackdisk decodes with the blitter */
    __os_Permit(sysbase);
}

void sys_os_pause(void)
{
    void *sysbase = OS_SYSBASE;
    UWORD i;
    if (!taken || !resumed)
        return;
    __os_Forbid(sysbase);
    __os_OwnBlitter(gfxbase);
    __os_WaitBlit(gfxbase);
    REGW(DMACON) = DMAF_DISK;
    for (i = 0; i < 128; i++)             /* keys may have changed meanwhile */
        key_state[i] = key_pressed[i] = 0;
    kbd_last = KBD_SDR;
    __os_AddIntServer(sysbase, INTB_PORTS, &kbd_int);
    resumed = 0;
}

void *sys_dosbase(void)
{
    if (!dosbase)
        dosbase = __os_OpenLibrary(OS_SYSBASE, "dos.library", 0);
    return dosbase;
}

void sys_exit(void)
{
    void *sysbase = OS_SYSBASE;
    UWORD i;

    if (resumed)
        sys_os_pause();
    if (!taken)
        goto free_mem;
    taken = 0;
    sys_wait_line(vblank_line);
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

free_mem:
    if (dosbase) {
        __os_CloseLibrary(sysbase, dosbase);
        dosbase = NULL;
    }
    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (allocs[i]) {
            __os_FreeMem(sysbase, allocs[i], alloc_size[i]);
            allocs[i] = NULL;
        }
    }
}

void *sys_alloc(ULONG bytes, UWORD where)
{
    UWORD i;
    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (!allocs[i]) {
            void *p = __os_AllocMem(OS_SYSBASE, bytes,
                                    (where == MEM_CHIP ? MEMF_CHIP : MEMF_ANY) | MEMF_CLEAR);
            if (p) { allocs[i] = p; alloc_size[i] = bytes; }
            return p;
        }
    }
    return NULL;
}

void *sys_alloc_chip(ULONG bytes) { return sys_alloc(bytes, MEM_CHIP); }

void sys_free(void *p)
{
    UWORD i;
    if (!p)
        return;
    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (allocs[i] == p) {
            __os_FreeMem(OS_SYSBASE, p, alloc_size[i]);
            allocs[i] = NULL;
            return;
        }
    }
}

void sys_wait_vbl(void)
{
    ULONG f = sys_frame_count;
    while (sys_frame_count == f)
        ;
}

void sys_wait_line(UWORD line)
{
    /* until the beam has reached the line; returns at once if it is already
       past it (but not at the top of the next frame) */
    while (((REGL(VPOSR) >> 8) & 0x1ff) < line)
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

/* ---- file.c ---- */
/* run DOS with the OS awake; returns whether we have to pause again */
static BOOL file_os_begin(void)
{
    if (!sys_is_taken())
        return 0;
    sys_os_resume();
    return 1;
}

static void file_os_end(BOOL was_taken)
{
    if (was_taken)
        sys_os_pause();
}

static LONG file_open(const char *name, LONG *size)
{
    void *dos = sys_dosbase();
    LONG fh;
    if (!dos)
        return 0;
    fh = __os_Open(dos, name, MODE_OLDFILE);
    if (fh && size) {
        __os_Seek(dos, fh, 0, OFFSET_END);
        *size = __os_Seek(dos, fh, 0, OFFSET_BEGINNING);  /* returns old position */
    }
    return fh;
}

LONG file_size(const char *name)
{
    BOOL was = file_os_begin();
    LONG size = -1, fh = file_open(name, &size);
    if (fh)
        __os_Close(sys_dosbase(), fh);
    else
        size = -1;
    file_os_end(was);
    return size;
}

void *file_load(const char *name, ULONG *size, UWORD where)
{
    BOOL was = file_os_begin();
    LONG len = 0, fh = file_open(name, &len);
    void *buf = NULL;

    if (fh) {
        if (len > 0)
            buf = sys_alloc((ULONG)len, where);
        if (buf && __os_Read(sys_dosbase(), fh, buf, len) != len) {
            sys_free(buf);
            buf = NULL;
        }
        __os_Close(sys_dosbase(), fh);
    }
    file_os_end(was);
    if (buf && size)
        *size = (ULONG)len;
    return buf;
}

LONG file_read(const char *name, void *buf, ULONG max)
{
    BOOL was = file_os_begin();
    LONG got = -1, fh = file_open(name, NULL);
    if (fh) {
        got = __os_Read(sys_dosbase(), fh, buf, (LONG)max);
        __os_Close(sys_dosbase(), fh);
    }
    file_os_end(was);
    return got;
}

BOOL file_save(const char *name, const void *data, ULONG size)
{
    BOOL was = file_os_begin();
    void *dos = sys_dosbase();
    BOOL ok = 0;
    LONG fh = dos ? __os_Open(dos, name, MODE_NEWFILE) : 0;
    if (fh) {
        ok = __os_Write(dos, fh, data, (LONG)size) == (LONG)size;
        __os_Close(dos, fh);
    }
    file_os_end(was);
    return ok;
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

void cop_jump(const UWORD *list)
{
    cop_move(COP2LC, (UWORD)((ULONG)list >> 16));
    cop_move(COP2LC + 2, (UWORD)(ULONG)list);
    cop_move(COPJMP2, 0);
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
static UWORD disp_flags, disp_dual, disp_con1;

void bm_init(Bitmap *bm, void *chipmem, UWORD w, UWORD h, UWORD depth)
{
    bm->data  = (UBYTE *)chipmem;
    bm->w     = w;
    bm->h     = h;
    bm->depth = depth;
    bm->bpr   = (UWORD)(((w + 15) >> 4) * 2);
    bm->flags = 0;
}

UBYTE *bm_row(const Bitmap *bm, UWORD y, UWORD plane)
{
    return bm->data + mul16(y, mul16(bm->bpr, bm->depth)) + mul16(plane, bm->bpr);
}

void bm_make_mask(Bitmap *mask, const Bitmap *src)
{
    UWORD words = (UWORD)(src->bpr >> 1), y, p, i;
    const UWORD *in = (const UWORD *)src->data;
    UWORD *out = (UWORD *)mask->data;

    for (y = 0; y < src->h; y++, out += words) {
        for (i = 0; i < words; i++) out[i] = *in++;
        for (p = 1; p < src->depth; p++)
            for (i = 0; i < words; i++) out[i] |= *in++;
    }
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

/* height = visible lines: SCREEN_H, or less if the bitmap is shorter */
static void display_build(UWORD planes, UWORD bplcon0, UWORD flags, UWORD height)
{
    UWORD i;
    disp_flags = flags;
    disp_con1 = 0;

    cop_begin(coplist);
    cop_move(DIWSTRT, 0x2c81);
    if (height > display_height) height = display_height;
    cop_move(DIWSTOP, (UWORD)((((0x2c + height) & 0xff) << 8) | 0xc1));
    cop_move(DDFSTRT, (flags & DISPLAY_HSCROLL) ? 0x0030 : 0x0038);
    cop_move(DDFSTOP, 0x00d0);
    cop_move(BPLCON0, bplcon0);
    cop_bplcon1 = cop_pos() + 1;
    cop_move(BPLCON1, 0);
    cop_move(BPLCON2, 0x0024);           /* sprites in front of the playfields */
    cop_mod = cop_pos() + 1;
    cop_move(BPL1MOD, 0);
    cop_move(BPL2MOD, 0);
    cop_bpl = cop_pos();
    for (i = 0; i < planes; i++) {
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
}

void display_init(const Bitmap *bm, UWORD flags)
{
    UWORD con0 = (UWORD)((bm->depth << 12) | 0x0200);
    if (bm->depth == 6 && !(flags & DISPLAY_EHB) &&
        ((flags & DISPLAY_HAM) || (bm->flags & BM_HAM)))
        con0 |= 0x0800;                  /* HAM; otherwise 6 planes = EHB */
    disp_dual = 0;
    display_build(bm->depth, con0, flags, bm->h);
    display_show(bm, 0, 0);
    cop_start(coplist);
}

BOOL display_init_dual(const Bitmap *pf1, const Bitmap *pf2, UWORD flags)
{
    UWORD planes = (UWORD)(pf1->depth + pf2->depth);
    if (pf2->depth < 1 || pf1->depth > 3 ||
        (pf1->depth != pf2->depth && pf1->depth != pf2->depth + 1))
        return 0;
    disp_dual = 1;
    display_build(planes, (UWORD)((planes << 12) | 0x0600), flags,      /* DBLPF */
                  pf1->h < pf2->h ? pf1->h : pf2->h);
    display_show_pf(1, pf1, 0, 0);
    display_show_pf(2, pf2, 0, 0);
    cop_start(coplist);
    return 1;
}

void display_on(void)
{
    REGW(DMACON) = DMAF_SETCLR | DMAF_MASTER | DMAF_RASTER | DMAF_COPPER |
                   DMAF_SPRITE | DMAF_BLITTER;
}

/* pf 0 = single playfield (all planes in order), 1 = odd planes, 2 = even */
static void display_set(UWORD pf, const Bitmap *bm, UWORD x, UWORD y)
{
    UWORD i, fetch, delay = 0, slot, step;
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

    p = (ULONG)bm->data + mul16(y, mul16(bm->bpr, bm->depth)) + word * 2;
    if (pf == 0) {
        disp_con1 = (UWORD)(delay | (delay << 4));
        cop_mod[0] = cop_mod[2] = (UWORD)(bm->bpr * bm->depth - fetch);
        slot = 0; step = 1;
    } else if (pf == 1) {
        disp_con1 = (UWORD)((disp_con1 & 0xf0) | delay);
        cop_mod[0] = (UWORD)(bm->bpr * bm->depth - fetch);
        slot = 0; step = 2;
    } else {
        disp_con1 = (UWORD)((disp_con1 & 0x0f) | (delay << 4));
        cop_mod[2] = (UWORD)(bm->bpr * bm->depth - fetch);
        slot = 1; step = 2;
    }
    *cop_bplcon1 = disp_con1;
    for (i = 0; i < bm->depth; i++, p += bm->bpr, slot = (UWORD)(slot + step)) {
        cop_bpl[slot * 4 + 1] = (UWORD)(p >> 16);
        cop_bpl[slot * 4 + 3] = (UWORD)p;
    }
}

void display_show(const Bitmap *bm, UWORD x, UWORD y)
{
    display_set(disp_dual ? 1 : 0, bm, x, y);
}

void display_show_pf(UWORD pf, const Bitmap *bm, UWORD x, UWORD y)
{
    display_set(disp_dual ? (pf == 2 ? 2 : 1) : 0, bm, x, y);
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

/* ---- iff.c ---- */
static ULONG iff_be32(const UBYTE *p)
{
    return ((ULONG)p[0] << 24) | ((ULONG)p[1] << 16) | ((ULONG)p[2] << 8) | p[3];
}

static UWORD iff_be16(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }

static BOOL iff_id(const UBYTE *p, const char *id)
{
    return p[0] == (UBYTE)id[0] && p[1] == (UBYTE)id[1] &&
           p[2] == (UBYTE)id[2] && p[3] == (UBYTE)id[3];
}

/* ByteRun1: unpack exactly n bytes; returns new source pointer or NULL */
static const UBYTE *iff_unpack(const UBYTE *src, const UBYTE *end, UBYTE *dst, UWORD n)
{
    while (n) {
        BYTE c;
        UWORD k;
        if (src >= end) return NULL;
        c = (BYTE)*src++;
        if (c >= 0) {                     /* copy c+1 bytes */
            k = (UWORD)(c + 1);
            if (k > n || src + k > end) return NULL;
            n = (UWORD)(n - k);
            while (k--) *dst++ = *src++;
        } else if (c != -128) {           /* repeat next byte -c+1 times */
            k = (UWORD)(1 - c);
            if (k > n || src >= end) return NULL;
            n = (UWORD)(n - k);
            while (k--) *dst++ = *src;
            src++;
        }
    }
    return src;
}

BOOL iff_load(const char *name, Bitmap *bm, UWORD *palette, UWORD *ncolours)
{
    ULONG size;
    UBYTE *file = (UBYTE *)file_load(name, &size, MEM_ANY);
    const UBYTE *p, *end, *body = NULL;
    ULONG body_len = 0;
    UWORD w = 0, h = 0, depth = 0, masking = 0, compression = 0, y, pl;
    ULONG camg = 0;
    BOOL ok = 0;

    if (ncolours) *ncolours = 0;
    if (!file) return 0;
    if (size < 12 || !iff_id(file, "FORM") || !iff_id(file + 8, "ILBM"))
        goto done;

    end = file + size;
    p = file + 12;
    while (p + 8 <= end) {
        ULONG len = iff_be32(p + 4);
        const UBYTE *data = p + 8;
        if (data + len > end) break;
        if (iff_id(p, "BMHD") && len >= 20) {
            w = iff_be16(data);
            h = iff_be16(data + 2);
            depth = data[8];
            masking = data[9];
            compression = data[10];
        } else if (iff_id(p, "CMAP")) {
            UWORD i, n = (UWORD)(len / 3);
            if (n > 32) n = 32;
            for (i = 0; i < n && palette; i++) {
                const UBYTE *c = data + i * 3;
                palette[i] = (UWORD)(((c[0] >> 4) << 8) | ((c[1] >> 4) << 4) | (c[2] >> 4));
            }
            if (ncolours) *ncolours = n;
        } else if (iff_id(p, "CAMG") && len >= 4) {
            camg = iff_be32(data);
        } else if (iff_id(p, "BODY")) {
            body = data;
            body_len = len;
        }
        p = data + len + (len & 1);
    }

    if (!body || !w || !h || depth < 1 || depth > 6 || compression > 1)
        goto done;

    {
        ULONG bytes = BM_BYTES(w, h, depth);
        void *mem = sys_alloc(bytes, MEM_CHIP);
        const UBYTE *src = body, *bend = body + body_len;
        UBYTE skip[128];
        if (!mem) goto done;
        bm_init(bm, mem, w, h, depth);
        for (y = 0; y < h && src; y++) {
            for (pl = 0; pl < depth + (masking == 1 ? 1 : 0) && src; pl++) {
                UBYTE *dst = (pl < depth) ? bm_row(bm, y, pl) : skip;
                if (pl >= depth && bm->bpr > sizeof(skip)) { src = NULL; break; }
                if (compression) {
                    src = iff_unpack(src, bend, dst, bm->bpr);
                } else {
                    UWORD k;
                    if (src + bm->bpr > bend) { src = NULL; break; }
                    for (k = 0; k < bm->bpr; k++) *dst++ = *src++;
                }
            }
        }
        if (src) {
            ok = 1;
            bm->flags = (UWORD)(camg & (BM_HAM | BM_EHB));
        } else sys_free(mem);
    }
done:
    sys_free(file);
    return ok;
}

static const BYTE iff_fib[16] = { -34, -21, -13, -8, -5, -3, -2, -1, 0, 1, 2, 3, 5, 8, 13, 21 };

BOOL iff_load_sound(const char *name, Sound *snd)
{
    ULONG size, one = 0, rep = 0, body_len = 0, n, i, vol = 0x10000UL;
    UBYTE *file = (UBYTE *)file_load(name, &size, MEM_ANY);
    const UBYTE *p, *end, *body = NULL;
    UWORD rate = 0, comp = 0;
    BYTE *out;
    BOOL have_vhdr = 0;

    if (!file) return 0;
    if (size < 12 || !iff_id(file, "FORM") || !iff_id(file + 8, "8SVX")) {
        sys_free(file);
        return 0;
    }
    end = file + size;
    p = file + 12;
    while (p + 8 <= end) {
        ULONG len = iff_be32(p + 4);
        const UBYTE *data = p + 8;
        if (data + len > end) break;
        if (iff_id(p, "VHDR") && len >= 20) {
            one  = iff_be32(data);
            rep  = iff_be32(data + 4);
            rate = iff_be16(data + 12);
            comp = data[15];
            vol  = iff_be32(data + 16);
            have_vhdr = 1;
        } else if (iff_id(p, "BODY")) {
            body = data;
            body_len = len;
        }
        p = data + len + (len & 1);
    }
    if (!have_vhdr || !body || !rate || comp > 1) {
        sys_free(file);
        return 0;
    }

    n = comp ? (body_len >= 2 ? (body_len - 2) * 2 : 0) : body_len;  /* decoded samples */
    if (one + rep > 0 && one + rep < n) n = one + rep;               /* first octave */
    n &= ~1UL;                                                        /* Paula plays words */
    if (n > 131070UL) n = 131070UL;
    if (one > n) one = n;
    if (one + rep > n) rep = n - one;
    out = n ? (BYTE *)sys_alloc(n, MEM_CHIP) : NULL;
    if (!out) { sys_free(file); return 0; }

    if (comp) {                                  /* Fibonacci delta */
        BYTE x = (BYTE)body[1];
        for (i = 0; i < n; i++) {
            UBYTE b = body[2 + (i >> 1)];
            x = (BYTE)(x + iff_fib[(i & 1) ? (b & 15) : (b >> 4)]);
            out[i] = x;
        }
    } else {
        for (i = 0; i < n; i++) out[i] = (BYTE)body[i];
    }
    sys_free(file);

    snd->data = out;
    snd->len = (UWORD)(n / 2);
    snd->loop_start = (UWORD)((one & ~1UL) / 2);
    snd->loop_len = (UWORD)((rep & ~1UL) / 2);
    if (snd->loop_start + snd->loop_len > snd->len) snd->loop_len = 0;
    {
        ULONG per = 3546895UL / rate;
        snd->period = (UWORD)(per < 124 ? 124 : (per > 65535UL ? 65535UL : per));
    }
    vol >>= 10;                                  /* Fixed 16.16, 1.0 -> 64 */
    snd->volume = (UBYTE)(vol > 64 ? 64 : vol);
    snd->rate = rate;
    return 1;
}

BOOL iff_load_palette(const char *name, UWORD *palette, UWORD *ncolours)
{
    ULONG size;
    UBYTE *file = (UBYTE *)file_load(name, &size, MEM_ANY);
    const UBYTE *p, *end;
    BOOL ok = 0;

    if (ncolours) *ncolours = 0;
    if (!file) return 0;
    if (size >= 12 && iff_id(file, "FORM") && iff_id(file + 8, "ILBM")) {
        end = file + size;
        p = file + 12;
        while (p + 8 <= end) {
            ULONG len = iff_be32(p + 4);
            const UBYTE *data = p + 8;
            if (data + len > end) break;
            if (iff_id(p, "CMAP")) {
                UWORD i, n = (UWORD)(len / 3);
                if (n > 32) n = 32;
                for (i = 0; i < n; i++) {
                    const UBYTE *c = data + i * 3;
                    palette[i] = (UWORD)(((c[0] >> 4) << 8) | ((c[1] >> 4) << 4) | (c[2] >> 4));
                }
                if (ncolours) *ncolours = n;
                ok = n > 0;
                break;
            }
            p = data + len + (len & 1);
        }
    }
    sys_free(file);
    return ok;
}

/* ---- blit.c ---- */
void blit_wait(void)
{
    (void)REGW(DMACONR);                 /* early Agnus: first read can be wrong */
    while (REGW(DMACONR) & DMAF_BBUSY)
        ;
}

static UBYTE *bm_addr(const Bitmap *bm, UWORD x, UWORD y)
{
    return bm->data + mul16(y, mul16(bm->bpr, bm->depth)) + ((x >> 4) << 1);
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

BOOL blit_hit(const Bob *bob, const Bitmap *mask, WORD x, WORD y)
{
    UWORD px = (UWORD)x, py = (UWORD)y;
    UWORD stride = (UWORD)(bob->w >> 3);     /* bytes per row of one plane */
    ULONG m, a;

    /* as unsigned numbers, negative positions are too big as well */
    if (px > (UWORD)(mask->w - bob->w) || py > (UWORD)(mask->h - bob->h))
        return 0;
    m = (ULONG)bob->mask;
    a = (ULONG)mask->data + mul16(py, mask->bpr) + (UWORD)((px >> 4) << 1);

    blit_wait();
    REGW(BLTCON0) = (UWORD)((px << 12) | 0x0cc0);          /* AB, D not written */
    REGW(BLTCON1) = 0;
    REGL(BLTAFWM) = 0xffff0000;              /* first and last word: the extra
                                                word for the shift is masked out */
    REGW(BLTAMOD) = (UWORD)(mul16(stride, bob->depth) - stride - 2);
    REGW(BLTBMOD) = (UWORD)(mask->bpr - stride - 2);
    REGL(BLTAPT)  = m;
    REGL(BLTBPT)  = a;
    REGW(BLTSIZE) = (UWORD)((bob->h << 6) | ((stride >> 1) + 1));
    while (REGW(DMACONR) & DMAF_BBUSY)
        ;
    return !(REGW(DMACONR) & DMAF_BZERO);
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

BOOL tilemap_hit(const Tilemap *tm, const Bob *bob, const Bitmap *mask,
                 WORD x, WORD y)
{
    /* all in 16 bit: 32 bit sums are slow on the 68000 */
    UWORD px = (UWORD)x, py = (UWORD)y, w = bob->w, h = bob->h;
    UWORD cols, rows, i;
    const UBYTE *row;

    /* as unsigned numbers, negative positions are too big as well */
    if (px > (UWORD)(mask->w - w) || py > (UWORD)(mask->h - h)) return 0;

    row  = tm->map + mul16(py >> 4, tm->w) + (UWORD)(px >> 4);
    cols = (UWORD)((UWORD)((px & 15) + w + 15) >> 4);
    rows = (UWORD)((UWORD)((py & 15) + h + 15) >> 4);
    for (; rows; rows--, row += tm->w)
        for (i = 0; i < cols; i++)
            if (row[i]) return blit_hit(bob, mask, x, y);
    return 0;
}

BOOL tilemap_load(Tilemap *tm, const Bitmap *tiles, const char *name,
                  UWORD w, UWORD h)
{
    ULONG size;
    UBYTE *f = (UBYTE *)file_load(name, &size, MEM_ANY);

    if (!f) return 0;
    if (size != (ULONG)w * h) {
        sys_free(f);
        return 0;
    }
    tilemap_init(tm, tiles, f, w, h);
    return 1;
}

BOOL tiles_from_sheet(Bitmap *strip, const Bitmap *sheet, UWORD count)
{
    UWORD cols = (UWORD)(sheet->w / TILE_SIZE), rows = (UWORD)(sheet->h / TILE_SIZE), i;
    void *mem;

    if (!cols || !rows) return 0;
    if (count == 0 || count > cols * rows) count = (UWORD)(cols * rows);
    mem = sys_alloc(BM_BYTES(TILE_SIZE, (ULONG)count * TILE_SIZE, sheet->depth), MEM_CHIP);
    if (!mem) return 0;
    bm_init(strip, mem, TILE_SIZE, (UWORD)(count * TILE_SIZE), sheet->depth);
    for (i = 0; i < count; i++)
        blit_copy(sheet, (UWORD)((i % cols) * TILE_SIZE), (UWORD)((i / cols) * TILE_SIZE),
                  strip, 0, (UWORD)(i * TILE_SIZE), TILE_SIZE, TILE_SIZE);
    blit_wait();
    return 1;
}

/* ---- scroll.c ---- */
void scroll_reset(Scroller *s)
{
    UWORD b;
    for (b = 0; b < 2; b++) { s->lo[b] = 1; s->hi[b] = 0; }
}

void scroll_init(Scroller *s, const Tilemap *tm, Bitmap **bufs, UWORD nbuf)
{
    WORD world = (WORD)(tm->w * TILE_SIZE);
    s->tm = tm;
    s->nbuf = (UWORD)(nbuf > 2 ? 2 : nbuf);
    s->buf[0] = bufs[0];
    s->buf[1] = s->nbuf > 1 ? bufs[1] : bufs[0];
    s->camx = 0;
    s->maxx = (UWORD)(world > SCREEN_W ? world - SCREEN_W : 0);
    s->pf = 0;
    scroll_reset(s);
}

void scroll_use_playfield(Scroller *s, UWORD pf) { s->pf = pf; }

void scroll_set(Scroller *s, WORD camx)
{
    if (camx < 0) camx = 0;
    if ((UWORD)camx > s->maxx) camx = (WORD)s->maxx;
    s->camx = (UWORD)camx;
}

/* draw rows [r0, r1] of map column c at every place it appears in bm */
static void scroll_draw_col(Scroller *s, Bitmap *bm, WORD c, UWORD r0, UWORD r1)
{
    UWORD x, r;
    if (c < 0 || c >= (WORD)s->tm->w) return;
    for (x = (UWORD)((c % SCROLL_COLS) * TILE_SIZE); x + TILE_SIZE <= bm->w; x += SCROLL_PERIOD)
        for (r = r0; r <= r1 && r < s->tm->h; r++)
            tilemap_draw_tile(s->tm, bm, (UWORD)c, r, x, (UWORD)(r * TILE_SIZE));
}

void scroll_update(Scroller *s, UWORD b)
{
    Bitmap *bm = s->buf[b];
    WORD vlo = (WORD)(s->camx / TILE_SIZE);
    WORD vhi = (WORD)((s->camx + SCREEN_W - 1) / TILE_SIZE);
    UWORD last = (UWORD)(s->tm->h - 1);

    if (s->lo[b] > s->hi[b] || vhi < s->lo[b] || vlo > s->hi[b]) {
        /* nothing usable: draw the whole view */
        WORD c;
        for (c = vlo; c <= vhi; c++) scroll_draw_col(s, bm, c, 0, last);
        s->lo[b] = vlo; s->hi[b] = vhi;
        return;
    }
    while (s->hi[b] < vhi) {                 /* scrolling right */
        s->hi[b]++;
        scroll_draw_col(s, bm, s->hi[b], 0, last);
        if (s->hi[b] - s->lo[b] >= SCROLL_COLS) s->lo[b] = (WORD)(s->hi[b] - SCROLL_COLS + 1);
    }
    while (s->lo[b] > vlo) {                 /* scrolling left */
        s->lo[b]--;
        scroll_draw_col(s, bm, s->lo[b], 0, last);
        if (s->hi[b] - s->lo[b] >= SCROLL_COLS) s->hi[b] = (WORD)(s->lo[b] + SCROLL_COLS - 1);
    }
}

void scroll_show(Scroller *s, UWORD b)
{
    if (s->pf) display_show_pf(s->pf, s->buf[b], (UWORD)(s->camx % SCROLL_PERIOD), 0);
    else       display_show(s->buf[b], (UWORD)(s->camx % SCROLL_PERIOD), 0);
}

WORD scroll_bm_x(const Scroller *s, WORD worldx)
{
    return (WORD)((s->camx % SCROLL_PERIOD) + (worldx - (WORD)s->camx));
}

void scroll_redraw_rect(Scroller *s, UWORD b, WORD wx, WORD wy, UWORD w, UWORD h)
{
    WORD c, c0 = (WORD)(wx >> 4), c1 = (WORD)((wx + (WORD)w - 1) >> 4);
    WORD r0 = (WORD)(wy >> 4), r1 = (WORD)((wy + (WORD)h - 1) >> 4);
    if (r0 < 0) r0 = 0;
    if (r1 < r0) return;
    for (c = c0; c <= c1; c++)
        if (c >= s->lo[b] && c <= s->hi[b])
            scroll_draw_col(s, s->buf[b], c, (UWORD)r0, (UWORD)r1);
}

/* ---- text.c ---- */
/* Original 8x8 font for GFC.Amiga, ASCII 32-95. One byte per row,
   bit 7 = leftmost pixel. */
static const UBYTE text_font[64 * 8] = {
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,  /* 32 ' ' */
    0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x00,  /* 33 '!' */
    0x66,0x66,0x24,0x00,0x00,0x00,0x00,0x00,  /* 34 '"' */
    0x66,0xff,0x66,0x66,0x66,0xff,0x66,0x00,  /* 35 '#' */
    0x18,0x7e,0xc0,0x7c,0x06,0xfc,0x18,0x00,  /* 36 '$' */
    0xc6,0xcc,0x0c,0x18,0x30,0x66,0xc6,0x00,  /* 37 '%' */
    0x38,0x6c,0x38,0x76,0xdc,0xcc,0x76,0x00,  /* 38 '&' */
    0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00,  /* 39 ''' */
    0x0c,0x18,0x30,0x30,0x30,0x18,0x0c,0x00,  /* 40 '(' */
    0x30,0x18,0x0c,0x0c,0x0c,0x18,0x30,0x00,  /* 41 ')' */
    0x00,0x66,0x3c,0xff,0x3c,0x66,0x00,0x00,  /* 42 '*' */
    0x00,0x18,0x18,0x7e,0x18,0x18,0x00,0x00,  /* 43 '+' */
    0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30,  /* 44 ',' */
    0x00,0x00,0x00,0x7e,0x00,0x00,0x00,0x00,  /* 45 '-' */
    0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00,  /* 46 '.' */
    0x06,0x0c,0x18,0x30,0x60,0xc0,0x00,0x00,  /* 47 '/' */
    0x7c,0xc6,0xce,0xd6,0xe6,0xc6,0x7c,0x00,  /* 48 '0' */
    0x18,0x38,0x78,0x18,0x18,0x18,0x7e,0x00,  /* 49 '1' */
    0x7c,0xc6,0x06,0x1c,0x70,0xc0,0xfe,0x00,  /* 50 '2' */
    0x7c,0xc6,0x06,0x3c,0x06,0xc6,0x7c,0x00,  /* 51 '3' */
    0x0e,0x1e,0x36,0x66,0xfe,0x06,0x06,0x00,  /* 52 '4' */
    0xfe,0xc0,0xfc,0x06,0x06,0xc6,0x7c,0x00,  /* 53 '5' */
    0x3c,0x60,0xc0,0xfc,0xc6,0xc6,0x7c,0x00,  /* 54 '6' */
    0xfe,0x06,0x0c,0x18,0x30,0x30,0x30,0x00,  /* 55 '7' */
    0x7c,0xc6,0xc6,0x7c,0xc6,0xc6,0x7c,0x00,  /* 56 '8' */
    0x7c,0xc6,0xc6,0x7e,0x06,0x0c,0x78,0x00,  /* 57 '9' */
    0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00,  /* 58 ':' */
    0x00,0x18,0x18,0x00,0x18,0x18,0x30,0x00,  /* 59 ';' */
    0x0c,0x18,0x30,0x60,0x30,0x18,0x0c,0x00,  /* 60 '<' */
    0x00,0x00,0x7e,0x00,0x7e,0x00,0x00,0x00,  /* 61 '=' */
    0x30,0x18,0x0c,0x06,0x0c,0x18,0x30,0x00,  /* 62 '>' */
    0x7c,0xc6,0x06,0x1c,0x18,0x00,0x18,0x00,  /* 63 '?' */
    0x7c,0xc6,0xde,0xde,0xdc,0xc0,0x7c,0x00,  /* 64 '@' */
    0x38,0x6c,0xc6,0xc6,0xfe,0xc6,0xc6,0x00,  /* 65 'A' */
    0xfc,0xc6,0xc6,0xfc,0xc6,0xc6,0xfc,0x00,  /* 66 'B' */
    0x7c,0xc6,0xc0,0xc0,0xc0,0xc6,0x7c,0x00,  /* 67 'C' */
    0xf8,0xcc,0xc6,0xc6,0xc6,0xcc,0xf8,0x00,  /* 68 'D' */
    0xfe,0xc0,0xc0,0xfc,0xc0,0xc0,0xfe,0x00,  /* 69 'E' */
    0xfe,0xc0,0xc0,0xfc,0xc0,0xc0,0xc0,0x00,  /* 70 'F' */
    0x7c,0xc6,0xc0,0xde,0xc6,0xc6,0x7e,0x00,  /* 71 'G' */
    0xc6,0xc6,0xc6,0xfe,0xc6,0xc6,0xc6,0x00,  /* 72 'H' */
    0x7e,0x18,0x18,0x18,0x18,0x18,0x7e,0x00,  /* 73 'I' */
    0x1e,0x06,0x06,0x06,0xc6,0xc6,0x7c,0x00,  /* 74 'J' */
    0xc6,0xcc,0xd8,0xf0,0xd8,0xcc,0xc6,0x00,  /* 75 'K' */
    0xc0,0xc0,0xc0,0xc0,0xc0,0xc0,0xfe,0x00,  /* 76 'L' */
    0xc6,0xee,0xfe,0xd6,0xc6,0xc6,0xc6,0x00,  /* 77 'M' */
    0xc6,0xe6,0xf6,0xde,0xce,0xc6,0xc6,0x00,  /* 78 'N' */
    0x7c,0xc6,0xc6,0xc6,0xc6,0xc6,0x7c,0x00,  /* 79 'O' */
    0xfc,0xc6,0xc6,0xfc,0xc0,0xc0,0xc0,0x00,  /* 80 'P' */
    0x7c,0xc6,0xc6,0xc6,0xd6,0xcc,0x76,0x00,  /* 81 'Q' */
    0xfc,0xc6,0xc6,0xfc,0xd8,0xcc,0xc6,0x00,  /* 82 'R' */
    0x7c,0xc6,0xc0,0x7c,0x06,0xc6,0x7c,0x00,  /* 83 'S' */
    0xff,0x18,0x18,0x18,0x18,0x18,0x18,0x00,  /* 84 'T' */
    0xc6,0xc6,0xc6,0xc6,0xc6,0xc6,0x7c,0x00,  /* 85 'U' */
    0xc6,0xc6,0xc6,0xc6,0x6c,0x38,0x10,0x00,  /* 86 'V' */
    0xc6,0xc6,0xc6,0xd6,0xfe,0xee,0xc6,0x00,  /* 87 'W' */
    0xc6,0x6c,0x38,0x38,0x38,0x6c,0xc6,0x00,  /* 88 'X' */
    0xc3,0x66,0x3c,0x18,0x18,0x18,0x18,0x00,  /* 89 'Y' */
    0xfe,0x0c,0x18,0x30,0x60,0xc0,0xfe,0x00,  /* 90 'Z' */
    0x3c,0x30,0x30,0x30,0x30,0x30,0x3c,0x00,  /* 91 '[' */
    0xc0,0x60,0x30,0x18,0x0c,0x06,0x00,0x00,  /* 92 '\\' */
    0x3c,0x0c,0x0c,0x0c,0x0c,0x0c,0x3c,0x00,  /* 93 ']' */
    0x18,0x3c,0x66,0x00,0x00,0x00,0x00,0x00,  /* 94 '^' */
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,  /* 95 '_' */
};

const UBYTE *text_glyph(char c)
{
    UBYTE u = (UBYTE)c;
    if (u >= 'a' && u <= 'z') u = (UBYTE)(u - 32);
    if (u < 32 || u > 95) u = 32;
    return &text_font[(u - 32) * 8];
}

static void text_char(Bitmap *bm, UWORD x, UWORD y, char c, UBYTE fg, UBYTE bg)
{
    const UBYTE *gl = text_glyph(c);
    UWORD row, p, rows = 8;
    ULONG stride = mul16(bm->bpr, bm->depth);
    UBYTE *base = bm->data + mul16(y, stride) + (x >> 3);

    if (y + rows > bm->h) rows = (UWORD)(bm->h - y);
    for (row = 0; row < rows; row++, base += stride) {
        UBYTE bits = gl[row];
        UBYTE *b = base;
        for (p = 0; p < bm->depth; p++, b += bm->bpr) {
            UBYTE mask = (UBYTE)(1 << p);
            if (bg == TEXT_TRANSPARENT) {
                if (fg & mask) *b |= bits;
                else           *b &= (UBYTE)~bits;
            } else {
                *b = (UBYTE)(((fg & mask) ? bits : 0) | ((bg & mask) ? (UBYTE)~bits : 0));
            }
        }
    }
}

void text_draw(Bitmap *bm, UWORD x, UWORD y, const char *s, UBYTE fg, UBYTE bg)
{
    x &= (UWORD)~7;
    if (y >= bm->h) return;
    while (*s && x + 8 <= bm->w) {
        text_char(bm, x, y, *s++, fg, bg);
        x = (UWORD)(x + 8);
    }
}

void text_number(Bitmap *bm, UWORD x, UWORD y, ULONG value, UWORD digits,
                 UBYTE fg, UBYTE bg)
{
    char buf[11];
    WORD i;
    if (digits < 1) digits = 1;
    if (digits > 10) digits = 10;
    buf[digits] = 0;
    for (i = (WORD)(digits - 1); i >= 0; i--) {
        buf[i] = (char)('0' + value % 10);
        value /= 10;
    }
    text_draw(bm, x, y, buf, fg, bg);
}

/* ---- particle.c ---- */
void part_init(ParticleSys *ps, Particle *pool, UWORD max, const UBYTE *ramp, UWORD nramp)
{
    UWORD i;
    ps->p = pool;
    ps->max = max;
    ps->gravity = 0;
    ps->ramp = ramp;
    ps->nramp = nramp;
    ps->x0 = ps->y0 = 0;
    ps->x1 = ps->y1 = 0x7fff;
    for (i = 0; i < max; i++) {
        pool[i].life = 0;
        pool[i].at[0] = pool[i].at[1] = 0;
    }
}

void part_bounds(ParticleSys *ps, WORD x0, WORD y0, WORD x1, WORD y1)
{
    ps->x0 = x0; ps->y0 = y0; ps->x1 = x1; ps->y1 = y1;
}

Particle *part_emit(ParticleSys *ps, WORD x, WORD y, WORD dx, WORD dy, UWORD life)
{
    UWORD i;
    for (i = 0; i < ps->max; i++) {
        Particle *q = &ps->p[i];
        if (!q->life) {
            q->x = (WORD)(x * PART_FIX); q->y = (WORD)(y * PART_FIX);
            q->dx = dx; q->dy = dy;
            q->life = q->life0 = life ? life : 1;
            return q;
        }
    }
    return NULL;
}

void part_burst(ParticleSys *ps, WORD x, WORD y, UWORD count, UWORD speed, UWORD life)
{
    LONG s2 = (LONG)speed * speed;
    while (count--) {
        WORD dx, dy;
        UWORD l;
        do {                                   /* random point in a circle */
            dx = (WORD)((LONG)(sys_rand() % (2 * speed + 1)) - speed);
            dy = (WORD)((LONG)(sys_rand() % (2 * speed + 1)) - speed);
        } while ((LONG)dx * dx + (LONG)dy * dy > s2);
        l = (UWORD)(life - life / 4 + sys_rand() % (life / 2 + 1));
        if (!part_emit(ps, x, y, dx, dy, l))
            break;
    }
}

void part_update(ParticleSys *ps)
{
    Particle *q = ps->p, *end = ps->p + ps->max;
    WORD x0 = (WORD)(ps->x0 * PART_FIX), y0 = (WORD)(ps->y0 * PART_FIX);
    WORD x1 = (WORD)(ps->x1 < 2047 ? ps->x1 * PART_FIX : 0x7fff);
    WORD y1 = (WORD)(ps->y1 < 2047 ? ps->y1 * PART_FIX : 0x7fff);
    for (; q < end; q++) {
        if (!q->life)
            continue;
        q->dy = (WORD)(q->dy + ps->gravity);
        q->x = (WORD)(q->x + q->dx);
        q->y = (WORD)(q->y + q->dy);
        q->life--;
        if (q->x < x0 || q->y < y0 || q->x >= x1 || q->y >= y1)
            q->life = 0;
    }
}

void part_erase(ParticleSys *ps, Bitmap *bm, UWORD buf)
{
    Particle *q = ps->p + ps->max;            /* backwards: overlapping pixels come back right */
    UWORD planes = bm->depth, bpr = bm->bpr;
    buf &= 1;
    while (q-- > ps->p) {
        if (q->at[buf]) {
            UBYTE *b = bm->data + q->at[buf] - 1, bit = q->bit[buf], c = q->old[buf];
            UWORD pl;
            for (pl = 0; pl < planes; pl++, b += bpr, c >>= 1)
                *b = (UBYTE)((c & 1) ? (*b | bit) : (*b & ~bit));
            q->at[buf] = 0;
        }
    }
}

void part_draw(ParticleSys *ps, Bitmap *bm, UWORD buf)
{
    Particle *q = ps->p, *end = ps->p + ps->max;
    UWORD planes = bm->depth, bpr = bm->bpr, row = (UWORD)(bpr * planes);
    buf &= 1;
    for (; q < end; q++) {
        WORD x, y;
        UBYTE *b, bit, old = 0, c;
        UWORD pl;
        if (!q->life)
            continue;
        x = (WORD)(q->x >> 4);
        y = (WORD)(q->y >> 4);
        if (x < 0 || y < 0 || x >= (WORD)bm->w || y >= (WORD)bm->h) {
            q->life = 0;
            continue;
        }
        c = ps->ramp[(ULONG)(q->life0 - q->life) * ps->nramp / q->life0];
        b = bm->data + mul16(y, row) + (x >> 3);
        bit = (UBYTE)(0x80 >> (x & 7));
        q->at[buf] = (ULONG)(b - bm->data) + 1;
        q->bit[buf] = bit;
        for (pl = 0; pl < planes; pl++, b += bpr) {
            if (*b & bit) old |= (UBYTE)(1 << pl);
            *b = (UBYTE)((c & (1 << pl)) ? (*b | bit) : (*b & ~bit));
        }
        q->old[buf] = old;
    }
}

UWORD part_count(const ParticleSys *ps)
{
    UWORD i, n = 0;
    for (i = 0; i < ps->max; i++)
        if (ps->p[i].life) n++;
    return n;
}

/* ---- physics.c ---- */
void phys_move(Body *b)
{
    b->x += b->dx;
    b->y += b->dy;
}

/* Squared distance in pixels if the circles overlap, otherwise 0 (1 if the
   centres are the same). dx, dy: from a to b in pixels. */
static UWORD phys_near(const Body *a, const Body *b, WORD *dx, WORD *dy)
{
    WORD r = (WORD)((UWORD)(a->r + b->r) >> 4), x, y;
    UWORD d2;

    if (!a->r || !b->r) return 0;
    /* far apart in x or y: done without a multiplication */
    x = (WORD)((WORD)(b->x - a->x) >> 4);
    if (x >= r || x <= -r) return 0;
    y = (WORD)((WORD)(b->y - a->y) >> 4);
    if (y >= r || y <= -r) return 0;

    /* sqrt(x*x + y*y) < r is the same as x*x + y*y < r*r */
    if (smul16(x, x) + smul16(y, y) >= smul16(r, r)) return 0;
    d2 = (UWORD)(smul16(x, x) + smul16(y, y));
    *dx = x;
    *dy = y;
    return (UWORD)(d2 ? d2 : 1);
}

BOOL phys_hit(const Body *a, const Body *b)
{
    WORD dx, dy;
    return phys_near(a, b, &dx, &dy) != 0;
}

BOOL phys_bounce(Body *a, Body *b)
{
    WORD dx, dy, q, px, py;
    UWORD d2 = phys_near(a, b, &dx, &dy);
    LONG dot;

    if (!d2) return 0;
    if (!(dx | dy)) dy = 1;                    /* same centre: push apart vertically */

    /* how fast they approach along the line between the centres */
    dot = smul16(a->dx - b->dx, dx) + smul16(a->dy - b->dy, dy);
    if (dot <= 0) return 0;                    /* already moving apart */

    /* The direction would have to be divided by the distance twice. That is
       the same as dividing by d2 once, so there is no square root. */
    dot <<= 7;
    q = (dot >> 15) >= (LONG)d2 ? 32767 : sdiv16(dot, d2);
    px = (WORD)((smul16(dx, q) + 64) >> 7);
    py = (WORD)((smul16(dy, q) + 64) >> 7);

    if (a->mass == b->mass) {                  /* the usual case: swap this part */
        if (a->mass == PHYS_FIXED) return 0;
        a->dx -= px;  a->dy -= py;
        b->dx += px;  b->dy += py;
    } else {
        /* the lighter one gets more: 2 * other mass / both masses, in 1/128 */
        WORD fa = 256, fb = 256;
        if (a->mass != PHYS_FIXED && b->mass != PHYS_FIXED) {
            fa = sdiv16((LONG)b->mass << 8, a->mass + b->mass);
            fb = (WORD)(256 - fa);
        }
        if (a->mass != PHYS_FIXED) {
            a->dx -= (WORD)((smul16(px, fa) + 64) >> 7);
            a->dy -= (WORD)((smul16(py, fa) + 64) >> 7);
        }
        if (b->mass != PHYS_FIXED) {
            b->dx += (WORD)((smul16(px, fb) + 64) >> 7);
            b->dy += (WORD)((smul16(py, fb) + 64) >> 7);
        }
    }
    return 1;
}

UWORD phys_bounce_all(Body *list, UWORD n, void (*hit)(Body *a, Body *b))
{
    Body *a, *b, *end = list + n;
    UWORD count = 0;

    for (a = list; a < end; a++) {
        WORD x = a->x, y = a->y;
        UWORD ra = a->r;
        if (!ra) continue;
        for (b = a + 1; b < end; b++) {
            /* -r < d < r in one comparison: 0 < d + r < 2 * r without sign.
               Most pairs end here. */
            UWORD r = b->r, d;
            r += ra;
            d = b->x;  d -= x;  d += r;
            r += r;
            if (d >= r) continue;
            d = b->y;  d -= y;  d += (UWORD)(r >> 1);
            if (d >= r) continue;
            if (phys_bounce(a, b)) {
                count++;
                if (hit) hit(a, b);
            }
        }
    }
    return count;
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
    UWORD pot;
    if (!(CIAA_PRA & (port ? 0x80 : 0x40))) r |= JOY_FIRE;
    REGW(POTGO) = 0xff00;       /* the 4 pot lines as outputs, high; a button pulls its line low */
    pot = REGW(POTGOR);
    if (!(pot & (port ? 0x4000 : 0x0400))) r |= JOY_FIRE2;   /* DATRY / DATLY */
    if (!(pot & (port ? 0x1000 : 0x0100))) r |= JOY_FIRE3;   /* DATRX / DATLX */
    return r;
}

BOOL joy_quit(void)
{
    static BOOL held;
    static ULONG since;
    if (!(joy_read(1) & JOY_FIRE2)) {
        held = 0;
        return 0;
    }
    if (!held) {
        held = 1;
        since = sys_frame_count;
    }
    return sys_frame_count - since >= 2UL * sys_frame_rate();
}

BOOL mouse_left(void) { return !(CIAA_PRA & 0x40); }

static BOOL mouse_pot(UWORD bit)
{
    REGW(POTGO) = 0xff00;
    return !(REGW(POTGOR) & bit);
}

BOOL mouse_right(void)  { return mouse_pot(0x0400); }   /* DATLY, pin 9 */
BOOL mouse_middle(void) { return mouse_pot(0x0100); }   /* DATLX, pin 5 */

WORD mouse_x, mouse_y, mouse_dx, mouse_dy;
static WORD mouse_x0, mouse_y0, mouse_x1 = -1, mouse_y1;
static UWORD mouse_last;
static BOOL mouse_started;

static void mouse_clamp(void)
{
    if (mouse_x1 < 0)                       /* first use: whole screen */
        mouse_bounds(0, 0, 319, (WORD)(SCREEN_H - 1));
    if (mouse_x < mouse_x0) mouse_x = mouse_x0;
    if (mouse_x > mouse_x1) mouse_x = mouse_x1;
    if (mouse_y < mouse_y0) mouse_y = mouse_y0;
    if (mouse_y > mouse_y1) mouse_y = mouse_y1;
}

void mouse_bounds(WORD x0, WORD y0, WORD x1, WORD y1)
{
    mouse_x0 = x0; mouse_y0 = y0; mouse_x1 = x1; mouse_y1 = y1;
    mouse_clamp();
}

void mouse_set(WORD x, WORD y)
{
    mouse_x = x; mouse_y = y;
    mouse_clamp();
}

void mouse_update(void)
{
    UWORD d = REGW(JOY0DAT);                /* y counter in the high byte, x in the low byte */
    if (!mouse_started) {                   /* first call: no jump, start in the middle */
        mouse_started = 1;
        mouse_last = d;
        if (mouse_x1 < 0) mouse_set(160, (WORD)(SCREEN_H / 2));
        mouse_dx = mouse_dy = 0;
        return;
    }
    mouse_dx = (BYTE)((d & 0xff) - (mouse_last & 0xff));         /* counters wrap at 256 */
    mouse_dy = (BYTE)((d >> 8) - (mouse_last >> 8));
    mouse_last = d;
    mouse_x = (WORD)(mouse_x + mouse_dx);
    mouse_y = (WORD)(mouse_y + mouse_dy);
    mouse_clamp();
}

BOOL key_down(UBYTE rawkey) { return key_state[rawkey & 0x7f]; }

BOOL key_hit(UBYTE rawkey)
{
    UBYTE k = (UBYTE)(rawkey & 0x7f);
    if (!key_pressed[k])
        return 0;
    key_pressed[k] = 0;
    return 1;
}

/* ---- menu.c ---- */
#define MENU_LINE 10

static UWORD menu_rows(const Menu *m)
{
    UWORD top = (UWORD)(m->y + (m->title ? 2 * MENU_LINE : 0)), r = m->rows;
    if (!r)
        r = (UWORD)(top < SCREEN_H ? (SCREEN_H - top) / MENU_LINE : 1);
    if (r > m->count) r = m->count;
    return r ? r : 1;
}

static UWORD menu_top(const Menu *m)
{
    return (UWORD)(m->y + (m->title ? 2 * MENU_LINE : 0));
}

static void menu_line(Bitmap *bm, const Menu *m, const MenuState *st, UWORD i)
{
    UWORD x = m->x, y;
    BOOL s = (BOOL)(i == st->sel);
    if (i < st->first || i >= st->first + menu_rows(m)) return;
    y = (UWORD)(menu_top(m) + (i - st->first) * MENU_LINE);
    text_draw(bm, x, y, s ? ">" : " ", m->sel, m->bg);
    x += 16;
    if (m->numbers) {
        text_number(bm, x, y, i + 1, m->count > 99 ? 3 : 2, s ? m->sel : m->dim, m->bg);
        x = (UWORD)(x + (m->count > 99 ? 32 : 24));
    }
    text_draw(bm, x, y, m->items[i], s ? m->sel : m->fg, m->bg);
}

void menu_start(const Menu *m, MenuState *st, UWORD sel)
{
    UWORD rows = menu_rows(m);
    st->sel = (UWORD)(sel < m->count ? sel : 0);
    st->first = 0;
    if (st->sel >= rows) st->first = (UWORD)(st->sel - rows + 1);
    st->prev = joy_read(1);            /* a fire still held from before doesn't count */
    st->delay = 0;
}

void menu_draw(Bitmap *bm, const Menu *m, const MenuState *st)
{
    UWORD i;
    if (m->title) text_draw(bm, m->x, m->y, m->title, m->sel, m->bg);
    for (i = st->first; i < st->first + menu_rows(m); i++)
        menu_line(bm, m, st, i);
}

WORD menu_step(Bitmap *bm, const Menu *m, MenuState *st)
{
    UWORD j = joy_read(1), old = st->sel, rows = menu_rows(m);
    if (key_down(KEY_UP))   j |= JOY_UP;
    if (key_down(KEY_DOWN)) j |= JOY_DOWN;
    if (key_hit(KEY_ESC) || joy_quit()) return MENU_CANCEL;
    if ((j & JOY_FIRE & ~st->prev) || key_hit(KEY_RETURN)) {
        st->prev = j;
        return (WORD)st->sel;
    }
    st->prev = j;
    if (!(j & (JOY_UP | JOY_DOWN))) st->delay = 0;
    else if (st->delay) st->delay--;
    else {                             /* move, then repeat every 8 frames while held */
        if (j & JOY_UP)   st->sel = (UWORD)(st->sel ? st->sel - 1 : m->count - 1);
        if (j & JOY_DOWN) st->sel = (UWORD)(st->sel + 1 < m->count ? st->sel + 1 : 0);
        st->delay = 8;
    }
    if (st->sel != old) {
        UWORD f = st->first;
        if (st->sel < st->first) st->first = st->sel;
        if (st->sel >= st->first + rows) st->first = (UWORD)(st->sel - rows + 1);
        if (st->first != f) {          /* scrolled: redraw the whole list */
            UWORD i;
            for (i = st->first; i < st->first + rows; i++) {
                UWORD y = (UWORD)(menu_top(m) + (i - st->first) * MENU_LINE);
                UWORD x0 = (UWORD)(m->x & ~15u);
                blit_clear(bm, x0, y, (UWORD)(bm->w - x0), 8);   /* old, longer text goes */
            }
            blit_wait();
            if (m->bg)                 /* blit_clear leaves colour 0 */
                for (i = st->first; i < st->first + rows; i++) {
                    char blank[41]; UWORD k, n = (UWORD)((bm->w - m->x) / 8);
                    if (n > 40) n = 40;
                    for (k = 0; k < n; k++) blank[k] = ' ';
                    blank[n] = 0;
                    text_draw(bm, m->x, (UWORD)(menu_top(m) + (i - st->first) * MENU_LINE), blank, m->bg, m->bg);
                }
            for (f = st->first; f < st->first + rows; f++) menu_line(bm, m, st, f);
        } else {
            menu_line(bm, m, st, old);
            menu_line(bm, m, st, st->sel);
        }
    }
    return MENU_NONE;
}

WORD menu_run(Bitmap *bm, const Menu *m, UWORD *sel)
{
    MenuState st;
    WORD r;
    menu_start(m, &st, sel ? *sel : 0);
    menu_draw(bm, m, &st);
    while ((r = menu_step(bm, m, &st)) == MENU_NONE)
        sys_wait_vbl();
    if (sel) *sel = st.sel;
    return r;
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

/* start sample; after Paula has latched it, queue next/next_len (NULL = loop it) */
static void aud_start2(UBYTE ch, const BYTE *sample, UWORD len, UWORD period,
                       UBYTE volume, const BYTE *next, UWORD next_len)
{
    ch &= 3;
    REGW(DMACON) = (UWORD)(1 << ch);
    aud_wait_lines(2);
    REGL(AUD_LC(ch))  = (ULONG)sample;
    REGW(AUD_LEN(ch)) = len;
    REGW(AUD_PER(ch)) = period;
    REGW(AUD_VOL(ch)) = volume;
    REGW(DMACON) = (UWORD)(DMAF_SETCLR | (1 << ch));
    if (next) {
        aud_wait_lines(2);
        REGL(AUD_LC(ch))  = (ULONG)next;
        REGW(AUD_LEN(ch)) = next_len;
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

void sound_play(UBYTE ch, const Sound *s)
{
    if (s && s->data && s->len)
        aud_start2(ch, s->data, s->len, s->period, s->volume, silence, 1);
}

void sound_loop(UBYTE ch, const Sound *s)
{
    if (!s || !s->data || !s->len) return;
    if (s->loop_len)
        aud_start2(ch, s->data, s->len, s->period, s->volume,
                   s->data + (ULONG)s->loop_start * 2, s->loop_len);
    else
        aud_start2(ch, s->data, s->len, s->period, s->volume, NULL, 0);
}

/* ---- aga.c ---- */
#define DENISEID 0x07c
#define BPLCON3  0x106
#define BPLCON4  0x10c
#define FMODE    0x1fc

#define CON3_NORMAL 0x0c00       /* playfield 2 uses the colours from 8 on */
#define CON3_LOW    0x0e00       /* colour writes set the low 4 bits */

/* A sprite starts with 2 x 8 bytes of position, then every line has 8 bytes
   per plane, like an interleaved bitmap. It ends with 2 x 8 bytes of 0. */
#define SPR_HEAD 8               /* in words */
#define SPR_LINE 8

static __chip UWORD spr_empty[SPR_HEAD + 3];   /* + 3: it must start at a multiple of 8 bytes */

BOOL aga_present(void)
{
    return (REGW(DENISEID) & 0xff) == 0xf8;
}

void aga_init(void)
{
    REGW(FMODE)   = 0x000c;      /* sprites 64 pixels wide, bitplanes as on OCS */
    REGW(BPLCON3) = CON3_NORMAL;
    REGW(BPLCON4) = 0x0011;      /* sprites use the colours from 16 on */
}

void aga_cop_colors(UWORD first, const ULONG *rgb, UWORD count)
{
    UWORD i;

    /* The high 4 bits of red, green and blue first, that also sets the low ones */
    for (i = 0; i < count; i++)
        cop_move((UWORD)(COLOR00 + (first + i) * 2),
                 (UWORD)(((rgb[i] >> 12) & 0xf00) | ((rgb[i] >> 8) & 0x0f0) | ((rgb[i] >> 4) & 0x00f)));
    cop_move(BPLCON3, CON3_LOW);
    for (i = 0; i < count; i++)
        cop_move((UWORD)(COLOR00 + (first + i) * 2),
                 (UWORD)(((rgb[i] >> 8) & 0xf00) | ((rgb[i] >> 4) & 0x0f0) | (rgb[i] & 0x00f)));
    cop_move(BPLCON3, CON3_NORMAL);
}

BOOL aga_spr_init(AgaSprite *s, UWORD h)
{
    s->data = (UWORD *)sys_alloc_chip((2 * SPR_HEAD + (ULONG)h * SPR_LINE) * 2);
    if (!s->data) return 0;
    bm_init(&s->bm, s->data + SPR_HEAD, 64, h, 2);
    return 1;
}

void aga_spr_pos(AgaSprite *s, WORD x, WORD y)
{
    UWORD hstart = (UWORD)(x + 128), vstart = (UWORD)(y + 0x2c);
    UWORD vstop = (UWORD)(vstart + s->bm.h);

    s->data[0] = (UWORD)((vstart << 8) | ((hstart >> 1) & 0xff));
    s->data[4] = (UWORD)((vstop << 8) | ((vstart >> 6) & 4) | ((vstop >> 7) & 2) | (hstart & 1));
}

void aga_spr_show(UWORD channel, const AgaSprite *s)
{
    display_set_sprite_ptr(channel, s ? s->data : (UWORD *)(((ULONG)spr_empty + 7) & ~7UL));
}

void aga_spr_clear(void)
{
    UWORD i;
    for (i = 0; i < 8; i++) aga_spr_show(i, NULL);
}

#endif /* GFC_IMPLEMENTATION */
