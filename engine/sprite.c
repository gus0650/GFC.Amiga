#include "sprite.h"
#include "display.h"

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
