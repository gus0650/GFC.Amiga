#include "physics.h"

void phys_move(Body *b)
{
    b->x += b->dx;
    b->y += b->dy;
}

/* Squared distance in pixels if the circles overlap, otherwise 0 (1 if the
   centres are the same). dx, dy: from a to b in pixels. */
static UWORD phys_near(const Body *a, const Body *b, WORD *dx, WORD *dy)
{
    WORD r = (WORD)((UWORD)(a->r + b->r) >> 4), x, y;
    UWORD d2;

    if (!a->r || !b->r) return 0;
    /* far apart in x or y: done without a multiplication */
    x = (WORD)((WORD)(b->x - a->x) >> 4);
    if (x >= r || x <= -r) return 0;
    y = (WORD)((WORD)(b->y - a->y) >> 4);
    if (y >= r || y <= -r) return 0;

    /* sqrt(x*x + y*y) < r is the same as x*x + y*y < r*r */
    if (smul16(x, x) + smul16(y, y) >= smul16(r, r)) return 0;
    d2 = (UWORD)(smul16(x, x) + smul16(y, y));
    *dx = x;
    *dy = y;
    return (UWORD)(d2 ? d2 : 1);
}

BOOL phys_hit(const Body *a, const Body *b)
{
    WORD dx, dy;
    return phys_near(a, b, &dx, &dy) != 0;
}

BOOL phys_bounce(Body *a, Body *b)
{
    WORD dx, dy, q, px, py;
    UWORD d2 = phys_near(a, b, &dx, &dy);
    LONG dot;

    if (!d2) return 0;
    if (!(dx | dy)) dy = 1;                    /* same centre: push apart vertically */

    /* how fast they approach along the line between the centres */
    dot = smul16(a->dx - b->dx, dx) + smul16(a->dy - b->dy, dy);
    if (dot <= 0) return 0;                    /* already moving apart */

    /* The direction would have to be divided by the distance twice. That is
       the same as dividing by d2 once, so there is no square root. */
    dot <<= 7;
    q = (dot >> 15) >= (LONG)d2 ? 32767 : sdiv16(dot, d2);
    px = (WORD)((smul16(dx, q) + 64) >> 7);
    py = (WORD)((smul16(dy, q) + 64) >> 7);

    if (a->mass == b->mass) {                  /* the usual case: swap this part */
        if (a->mass == PHYS_FIXED) return 0;
        a->dx -= px;  a->dy -= py;
        b->dx += px;  b->dy += py;
    } else {
        /* the lighter one gets more: 2 * other mass / both masses, in 1/128 */
        WORD fa = 256, fb = 256;
        if (a->mass != PHYS_FIXED && b->mass != PHYS_FIXED) {
            fa = sdiv16((LONG)b->mass << 8, a->mass + b->mass);
            fb = (WORD)(256 - fa);
        }
        if (a->mass != PHYS_FIXED) {
            a->dx -= (WORD)((smul16(px, fa) + 64) >> 7);
            a->dy -= (WORD)((smul16(py, fa) + 64) >> 7);
        }
        if (b->mass != PHYS_FIXED) {
            b->dx += (WORD)((smul16(px, fb) + 64) >> 7);
            b->dy += (WORD)((smul16(py, fb) + 64) >> 7);
        }
    }
    return 1;
}

UWORD phys_bounce_all(Body *list, UWORD n, void (*hit)(Body *a, Body *b))
{
    Body *a, *b, *end = list + n;
    UWORD count = 0;

    for (a = list; a < end; a++) {
        WORD x = a->x, y = a->y;
        UWORD ra = a->r;
        if (!ra) continue;
        for (b = a + 1; b < end; b++) {
            /* -r < d < r in one comparison: 0 < d + r < 2 * r without sign.
               Most pairs end here. */
            UWORD r = b->r, d;
            r += ra;
            d = b->x;  d -= x;  d += r;
            r += r;
            if (d >= r) continue;
            d = b->y;  d -= y;  d += (UWORD)(r >> 1);
            if (d >= r) continue;
            if (phys_bounce(a, b)) {
                count++;
                if (hit) hit(a, b);
            }
        }
    }
    return count;
}
