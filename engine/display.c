#include "display.h"
#include "copper.h"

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
