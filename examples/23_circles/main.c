/* 23_circles - circle colliders: balls that bounce off each other and off the
   screen edges, like billiards without friction. The red ball is yours and
   has twice the mass; the line at the top flashes when it hits. The number is the time for all 28 pairs in raster
   lines (one frame has 313).
   Joystick: push the red ball.  ESC or fire: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define BALLS 8
#define R     8                     /* radius, the picture is 16 x 16 */
#define TOP   16                    /* the text is above */

static const UWORD palette[4] = { 0x013, 0xfff, 0x9ab, 0x024 };
static const UWORD ball_colours[3] = { 0xfff, 0x28d, 0xd22 };
static UWORD img[2][16 * 2];        /* 0 = blue, 1 = red */

static void make_balls(void)
{
    WORD x, y, n;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            WORD dx = (WORD)(2 * x - 15), dy = (WORD)(2 * y - 15);
            if (dx * dx + dy * dy > 256) continue;
            for (n = 0; n < 2; n++) {
                UWORD c = (UWORD)((x - 5) * (x - 5) + (y - 5) * (y - 5) < 5 ? 1 : 2 + n);
                if (c & 1) img[n][y * 2]     |= (UWORD)(0x8000 >> x);
                if (c & 2) img[n][y * 2 + 1] |= (UWORD)(0x8000 >> x);
            }
        }
}

static UWORD flash;                 /* frames the frame stays lit after a hit of the red ball */

static void on_hit(Body *a, Body *b)
{
    if (a->mass == 2 || b->mass == 2) flash = 6;
}

static UWORD beam(void) { return (UWORD)((REGL(VPOSR) >> 8) & 0x1ff); }

static void edges(Body *b)
{
    if (b->x < R * PHYS_FIX && b->dx < 0) b->dx = (WORD)-b->dx;
    if (b->x > (SCREEN_W - R) * PHYS_FIX && b->dx > 0) b->dx = (WORD)-b->dx;
    if (b->y < (TOP + R) * PHYS_FIX && b->dy < 0) b->dy = (WORD)-b->dy;
    if (b->y > (WORD)(SCREEN_H - R) * PHYS_FIX && b->dy > 0) b->dy = (WORD)-b->dy;
}

static WORD limit(WORD v) { return (WORD)(v > 64 ? 64 : v < -64 ? -64 : v); }

int main(void)
{
    static Body ball[BALLS];
    static VSprite spr[BALLS];
    Bitmap screen;
    UWORD i, hits = 0;
    void *mem;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 2));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 2);
    display_init(&screen, 0);
    pal_set(0, palette, 4);
    for (i = 17; i < 32; i += 4) pal_set(i, ball_colours, 3);
    display_on();
    text_draw(&screen, 8, 4, "LINES     HITS", 1, 0);
    for (i = 0; i < 320; i++) bm_plot(&screen, (WORD)i, TOP - 1, 2);

    make_balls();
    spr_mux_init(0, 8);
    for (i = 0; i < BALLS; i++) {
        ball[i].x = (WORD)((40 + (i & 3) * 80) * PHYS_FIX);
        ball[i].y = (WORD)((70 + (i >> 2) * 90 + (i & 1) * 14) * PHYS_FIX);
        ball[i].dx = (WORD)((sys_rand() & 63) - 32);
        ball[i].dy = (WORD)((sys_rand() & 63) - 32);
        ball[i].r = R * PHYS_FIX;
        ball[i].mass = (UWORD)(i ? 1 : 2);
        vspr_init(&spr[i], img[i ? 0 : 1], 16);
        spr_mux_add(&spr[i]);
    }

    while (!key_hit(KEY_ESC)) {
        UWORD joy = joy_read(1), t;
        if (joy & JOY_FIRE) break;
        if (joy & JOY_LEFT)  ball[0].dx = limit((WORD)(ball[0].dx - 3));
        if (joy & JOY_RIGHT) ball[0].dx = limit((WORD)(ball[0].dx + 3));
        if (joy & JOY_UP)    ball[0].dy = limit((WORD)(ball[0].dy - 3));
        if (joy & JOY_DOWN)  ball[0].dy = limit((WORD)(ball[0].dy + 3));

        for (i = 0; i < BALLS; i++) {
            phys_move(&ball[i]);
            edges(&ball[i]);
        }
        t = beam();
        hits = (UWORD)(hits + phys_bounce_all(ball, BALLS, on_hit));
        t = (UWORD)(beam() - t);

        for (i = 0; i < BALLS; i++) {
            spr[i].x = (WORD)((ball[i].x >> 4) - R);
            spr[i].y = (WORD)((ball[i].y >> 4) - R);
        }
        spr_mux_update();
        pal_set(2, &palette[flash ? 1 : 2], 1);     /* the line flashes */
        if (flash) flash--;
        text_number(&screen, 56, 4, t, 2, 1, 0);
        text_number(&screen, 128, 4, hits, 5, 1, 0);
        sys_wait_vbl();
    }
    sys_exit();
    return 0;
}
