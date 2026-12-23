/* aga.h - extras of the AGA chips (A1200, A4000): 24-bit colours in the
   copper list and hardware sprites 64 pixels wide. Everything else in the
   library also runs on AGA without this. */
#ifndef AGA_H
#define AGA_H
#include "hw.h"
#include "display.h"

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
