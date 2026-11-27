/* collide.h - collision tests: rectangles, pixel-exact vsprites,
   hardware collision register */
#ifndef COLLIDE_H
#define COLLIDE_H
#include "hw.h"
#include "sprite.h"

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
