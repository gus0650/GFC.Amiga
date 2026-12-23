/* display.h - interleaved bitmaps, PAL lowres display, palette */
#ifndef DISPLAY_H
#define DISPLAY_H
#include "hw.h"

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
