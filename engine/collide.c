#include "collide.h"

BOOL rect_overlap(const Rect *a, const Rect *b)
{
    return a->x < b->x + b->w && b->x < a->x + a->w &&
           a->y < b->y + b->h && b->y < a->y + a->h;
}

BOOL rect_contains(const Rect *r, WORD x, WORD y)
{
    return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

BOOL vspr_collide(const VSprite *a, const VSprite *b)
{
    WORD dx, y, y0, y1;

    if (!a->visible || !b->visible) return 0;
    dx = (WORD)(b->x - a->x);
    if (dx >= 16 || dx <= -16) return 0;
    y0 = a->y > b->y ? a->y : b->y;
    y1 = (WORD)(a->y + a->h < b->y + b->h ? a->y + a->h : b->y + b->h);

    for (y = y0; y < y1; y++) {
        const UWORD *ra = a->data + (y - a->y) * 2;
        const UWORD *rb = b->data + (y - b->y) * 2;
        ULONG ma = (ULONG)(ra[0] | ra[1]) << 16;
        ULONG mb = (ULONG)(rb[0] | rb[1]) << 16;
        if (dx >= 0) mb >>= dx;
        else         ma >>= -dx;
        if (ma & mb) return 1;
    }
    return 0;
}

BOOL vspr_rect(const VSprite *a, const Rect *r)
{
    Rect ra;
    if (!a->visible) return 0;
    ra.x = a->x; ra.y = a->y; ra.w = 16; ra.h = (WORD)a->h;
    return rect_overlap(&ra, r);
}

WORD vspr_collide_any(const VSprite *a, VSprite *const *list, UWORD n)
{
    UWORD i;
    for (i = 0; i < n; i++)
        if (list[i] != a && vspr_collide(a, list[i]))
            return (WORD)i;
    return -1;
}

void coll_hw_setup(UWORD clxcon) { REGW(CLXCON) = clxcon; }

UWORD coll_hw_read(void) { return REGW(CLXDAT); }
