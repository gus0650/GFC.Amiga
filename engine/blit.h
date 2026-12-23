/* blit.h - blitter: clear, copy, masked bobs. All bitmaps interleaved. */
#ifndef BLIT_H
#define BLIT_H
#include "display.h"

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
