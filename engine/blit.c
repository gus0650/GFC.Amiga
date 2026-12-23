#include "blit.h"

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
