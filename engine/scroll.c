#include "scroll.h"
#include "blit.h"

void scroll_reset(Scroller *s)
{
    UWORD b;
    for (b = 0; b < 2; b++) { s->lo[b] = 1; s->hi[b] = 0; }
}

void scroll_init(Scroller *s, const Tilemap *tm, Bitmap **bufs, UWORD nbuf)
{
    WORD world = (WORD)(tm->w * TILE_SIZE);
    s->tm = tm;
    s->nbuf = (UWORD)(nbuf > 2 ? 2 : nbuf);
    s->buf[0] = bufs[0];
    s->buf[1] = s->nbuf > 1 ? bufs[1] : bufs[0];
    s->camx = 0;
    s->maxx = (UWORD)(world > SCREEN_W ? world - SCREEN_W : 0);
    s->pf = 0;
    scroll_reset(s);
}

void scroll_use_playfield(Scroller *s, UWORD pf) { s->pf = pf; }

void scroll_set(Scroller *s, WORD camx)
{
    if (camx < 0) camx = 0;
    if ((UWORD)camx > s->maxx) camx = (WORD)s->maxx;
    s->camx = (UWORD)camx;
}

/* draw rows [r0, r1] of map column c at every place it appears in bm */
static void scroll_draw_col(Scroller *s, Bitmap *bm, WORD c, UWORD r0, UWORD r1)
{
    UWORD x, r;
    if (c < 0 || c >= (WORD)s->tm->w) return;
    for (x = (UWORD)((c % SCROLL_COLS) * TILE_SIZE); x + TILE_SIZE <= bm->w; x += SCROLL_PERIOD)
        for (r = r0; r <= r1 && r < s->tm->h; r++)
            tilemap_draw_tile(s->tm, bm, (UWORD)c, r, x, (UWORD)(r * TILE_SIZE));
}

void scroll_update(Scroller *s, UWORD b)
{
    Bitmap *bm = s->buf[b];
    WORD vlo = (WORD)(s->camx / TILE_SIZE);
    WORD vhi = (WORD)((s->camx + SCREEN_W - 1) / TILE_SIZE);
    UWORD last = (UWORD)(s->tm->h - 1);

    if (s->lo[b] > s->hi[b] || vhi < s->lo[b] || vlo > s->hi[b]) {
        /* nothing usable: draw the whole view */
        WORD c;
        for (c = vlo; c <= vhi; c++) scroll_draw_col(s, bm, c, 0, last);
        s->lo[b] = vlo; s->hi[b] = vhi;
        return;
    }
    while (s->hi[b] < vhi) {                 /* scrolling right */
        s->hi[b]++;
        scroll_draw_col(s, bm, s->hi[b], 0, last);
        if (s->hi[b] - s->lo[b] >= SCROLL_COLS) s->lo[b] = (WORD)(s->hi[b] - SCROLL_COLS + 1);
    }
    while (s->lo[b] > vlo) {                 /* scrolling left */
        s->lo[b]--;
        scroll_draw_col(s, bm, s->lo[b], 0, last);
        if (s->hi[b] - s->lo[b] >= SCROLL_COLS) s->hi[b] = (WORD)(s->lo[b] + SCROLL_COLS - 1);
    }
}

void scroll_show(Scroller *s, UWORD b)
{
    if (s->pf) display_show_pf(s->pf, s->buf[b], (UWORD)(s->camx % SCROLL_PERIOD), 0);
    else       display_show(s->buf[b], (UWORD)(s->camx % SCROLL_PERIOD), 0);
}

WORD scroll_bm_x(const Scroller *s, WORD worldx)
{
    return (WORD)((s->camx % SCROLL_PERIOD) + (worldx - (WORD)s->camx));
}

void scroll_redraw_rect(Scroller *s, UWORD b, WORD wx, WORD wy, UWORD w, UWORD h)
{
    WORD c, c0 = (WORD)(wx >> 4), c1 = (WORD)((wx + (WORD)w - 1) >> 4);
    WORD r0 = (WORD)(wy >> 4), r1 = (WORD)((wy + (WORD)h - 1) >> 4);
    if (r0 < 0) r0 = 0;
    if (r1 < r0) return;
    for (c = c0; c <= c1; c++)
        if (c >= s->lo[b] && c <= s->hi[b])
            scroll_draw_col(s, s->buf[b], c, (UWORD)r0, (UWORD)r1);
}
