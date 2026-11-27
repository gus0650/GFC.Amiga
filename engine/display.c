#include "display.h"
#include "copper.h"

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
