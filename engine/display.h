/* display.h - interleaved bitmaps, PAL lowres display, palette */
#ifndef DISPLAY_H
#define DISPLAY_H
#include "hw.h"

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
