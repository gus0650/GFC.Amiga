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
#include "hw.h"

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
