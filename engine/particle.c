#include "particle.h"
#include "sys.h"

void part_init(ParticleSys *ps, Particle *pool, UWORD max, const UBYTE *ramp, UWORD nramp)
{
    UWORD i;
    ps->p = pool;
    ps->max = max;
    ps->gravity = 0;
    ps->ramp = ramp;
    ps->nramp = nramp;
    ps->x0 = ps->y0 = 0;
    ps->x1 = ps->y1 = 0x7fff;
    for (i = 0; i < max; i++) {
        pool[i].life = 0;
        pool[i].at[0] = pool[i].at[1] = 0;
    }
}

void part_bounds(ParticleSys *ps, WORD x0, WORD y0, WORD x1, WORD y1)
{
    ps->x0 = x0; ps->y0 = y0; ps->x1 = x1; ps->y1 = y1;
}

Particle *part_emit(ParticleSys *ps, WORD x, WORD y, WORD dx, WORD dy, UWORD life)
{
    UWORD i;
    for (i = 0; i < ps->max; i++) {
        Particle *q = &ps->p[i];
        if (!q->life) {
            q->x = (WORD)(x * PART_FIX); q->y = (WORD)(y * PART_FIX);
            q->dx = dx; q->dy = dy;
            q->life = q->life0 = life ? life : 1;
            return q;
        }
    }
    return NULL;
}

void part_burst(ParticleSys *ps, WORD x, WORD y, UWORD count, UWORD speed, UWORD life)
{
    LONG s2 = (LONG)speed * speed;
    while (count--) {
        WORD dx, dy;
        UWORD l;
        do {                                   /* random point in a circle */
            dx = (WORD)((LONG)(sys_rand() % (2 * speed + 1)) - speed);
            dy = (WORD)((LONG)(sys_rand() % (2 * speed + 1)) - speed);
        } while ((LONG)dx * dx + (LONG)dy * dy > s2);
        l = (UWORD)(life - life / 4 + sys_rand() % (life / 2 + 1));
        if (!part_emit(ps, x, y, dx, dy, l))
            break;
    }
}

void part_update(ParticleSys *ps)
{
    Particle *q = ps->p, *end = ps->p + ps->max;
    WORD x0 = (WORD)(ps->x0 * PART_FIX), y0 = (WORD)(ps->y0 * PART_FIX);
    WORD x1 = (WORD)(ps->x1 < 2047 ? ps->x1 * PART_FIX : 0x7fff);
    WORD y1 = (WORD)(ps->y1 < 2047 ? ps->y1 * PART_FIX : 0x7fff);
    for (; q < end; q++) {
        if (!q->life)
            continue;
        q->dy = (WORD)(q->dy + ps->gravity);
        q->x = (WORD)(q->x + q->dx);
        q->y = (WORD)(q->y + q->dy);
        q->life--;
        if (q->x < x0 || q->y < y0 || q->x >= x1 || q->y >= y1)
            q->life = 0;
    }
}

void part_erase(ParticleSys *ps, Bitmap *bm, UWORD buf)
{
    Particle *q = ps->p + ps->max;            /* backwards: overlapping pixels come back right */
    UWORD planes = bm->depth, bpr = bm->bpr;
    buf &= 1;
    while (q-- > ps->p) {
        if (q->at[buf]) {
            UBYTE *b = bm->data + q->at[buf] - 1, bit = q->bit[buf], c = q->old[buf];
            UWORD pl;
            for (pl = 0; pl < planes; pl++, b += bpr, c >>= 1)
                *b = (UBYTE)((c & 1) ? (*b | bit) : (*b & ~bit));
            q->at[buf] = 0;
        }
    }
}

void part_draw(ParticleSys *ps, Bitmap *bm, UWORD buf)
{
    Particle *q = ps->p, *end = ps->p + ps->max;
    UWORD planes = bm->depth, bpr = bm->bpr, row = (UWORD)(bpr * planes);
    buf &= 1;
    for (; q < end; q++) {
        WORD x, y;
        UBYTE *b, bit, old = 0, c;
        UWORD pl;
        if (!q->life)
            continue;
        x = (WORD)(q->x >> 4);
        y = (WORD)(q->y >> 4);
        if (x < 0 || y < 0 || x >= (WORD)bm->w || y >= (WORD)bm->h) {
            q->life = 0;
            continue;
        }
        c = ps->ramp[(ULONG)(q->life0 - q->life) * ps->nramp / q->life0];
        b = bm->data + (ULONG)y * row + (x >> 3);
        bit = (UBYTE)(0x80 >> (x & 7));
        q->at[buf] = (ULONG)(b - bm->data) + 1;
        q->bit[buf] = bit;
        for (pl = 0; pl < planes; pl++, b += bpr) {
            if (*b & bit) old |= (UBYTE)(1 << pl);
            *b = (UBYTE)((c & (1 << pl)) ? (*b | bit) : (*b & ~bit));
        }
        q->old[buf] = old;
    }
}

UWORD part_count(const ParticleSys *ps)
{
    UWORD i, n = 0;
    for (i = 0; i < ps->max; i++)
        if (ps->p[i].life) n++;
    return n;
}
