/* 20_particles - CPU pixel particles over a background, double-buffered.
   Fireworks start on their own every second. Joystick moves the cursor,
   fire makes an explosion there (repeats while held). The background
   comes back exactly where particles were: each pixel remembers what was
   under it. LINES shows how many raster lines the frame's work took
   (a frame has 313 on PAL). Hold button 2 for 2 s or ESC: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"
#define MAX 200
#define DEPTH 3

static const UWORD palette[8] = { 0x000, 0x223, 0x334, 0xfff, 0xff8, 0xfb2, 0xe50, 0x911 };
static const UBYTE ramp[6] = { 3, 4, 5, 5, 6, 7 };   /* white, yellow, orange, red, dark red */

static Particle pool[MAX];
static UWORD cursor_img[16 * 2];

static void background(Bitmap *bm)
{   /* checkerboard in colours 1 and 2, 16 x 16 squares; written a whole
       row at a time with pointers (a function call per byte is slow) */
    UWORD y, x, p;
    for (y = 24; y < 256; y++) {
        UWORD phase = (UWORD)((y >> 4) & 1);
        for (p = 0; p < DEPTH; p++) {
            UBYTE *r = bm_row(bm, y, p);
            UBYTE on1 = (UBYTE)((1 & (1 << p)) ? 0xff : 0), on2 = (UBYTE)((2 & (1 << p)) ? 0xff : 0);
            for (x = 0; x < 40; x += 2) {
                UBYTE c = (UBYTE)((((x >> 1) + phase) & 1) ? on1 : on2);
                r[x] = c; r[x + 1] = c;
            }
        }
    }
    text_draw(bm, 8, 0, "GFC.AMIGA PARTICLES " VERSION, 4, 0);
    text_draw(bm, 8, 12, "PARTICLES", 3, 0);
    text_draw(bm, 136, 12, "LINES", 3, 0);
    text_draw(bm, 8, 240, "FIRE: BOOM  HOLD B2 (2 S): QUIT", 3, TEXT_TRANSPARENT);
}

int main(void)
{
    Bitmap bm[2];
    void *m0, *m1;
    ParticleSys ps;
    VSprite cursor;
    UWORD b = 0, i, delay = 0, lines = 0;
    ULONG frame = 0;

    if (!sys_init()) return 20;
    m0 = sys_alloc_chip(BM_BYTES(320, 256, DEPTH));
    m1 = sys_alloc_chip(BM_BYTES(320, 256, DEPTH));
    if (!m0 || !m1) { sys_exit(); return 20; }
    bm_init(&bm[0], m0, 320, 256, DEPTH);
    bm_init(&bm[1], m1, 320, 256, DEPTH);
    background(&bm[0]);
    background(&bm[1]);
    display_init(&bm[0], 0);
    pal_set(0, palette, 8);
    pal_set(17, palette + 3, 3);
    display_on();

    for (i = 0; i < 16; i++)                          /* cursor: a small cross */
        cursor_img[i * 2] = (UWORD)((i == 7 || i == 8) ? 0xfffe : 0x0180);
    spr_mux_init(0, 8);
    vspr_init(&cursor, cursor_img, 16);
    cursor.x = 152; cursor.y = 120;
    spr_mux_add(&cursor);

    part_init(&ps, pool, MAX, ramp, 6);
    ps.gravity = 1;                                   /* 1/16 pixel per frame per frame */
    part_bounds(&ps, 0, 24, 320, SCREEN_H);           /* keep off the text at the top */

    while (!key_hit(KEY_ESC) && !joy_quit()) {
        UWORD j = joy_read(1);
        Bitmap *back = &bm[b];
        if (j & JOY_LEFT  && cursor.x > 0)   cursor.x -= 3;
        if (j & JOY_RIGHT && cursor.x < 304) cursor.x += 3;
        if (j & JOY_UP    && cursor.y > 24)  cursor.y -= 3;
        if (j & JOY_DOWN  && cursor.y < 220) cursor.y += 3;
        if (delay) delay--;
        if (j & JOY_FIRE && !delay) {
            part_burst(&ps, (WORD)(cursor.x + 7), (WORD)(cursor.y + 7), 60, 40, 60);
            delay = 10;
        }
        if (frame % 50 == 0)                          /* a firework of its own */
            part_burst(&ps, (WORD)(40 + sys_rand() % 240), (WORD)(50 + sys_rand() % 80), 50, 32, 70);
        frame++;

        part_erase(&ps, back, b);                     /* what this buffer showed 2 frames ago */
        part_update(&ps);
        part_draw(&ps, back, b);
        text_number(back, 88, 12, part_count(&ps), 3, 4, 0);
        text_number(back, 184, 12, lines, 3, 4, 0);
        lines = (UWORD)((REGL(VPOSR) >> 8) & 0x1ff);  /* where the beam is: work done so far */

        display_show(back, 0, 0);
        spr_mux_update();
        sys_wait_vbl();
        b ^= 1;
    }
    sys_exit();
    return 0;
}
