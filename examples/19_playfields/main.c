/* 19_playfields - dual playfield with display_show_pf().
   Two independent 2-plane bitmaps, 640 x 320 each:
   playfield 1 in front (colours 0-3): a grid of rings,
   playfield 2 behind (colours 8-11): a brick wall.
   Joystick moves the back playfield, hold fire to move the front one.
   Each is positioned with display_show_pf(pf, bm, x, y). ESC: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.3"
#define W 640
#define H 320

static const UWORD palette[16] = {
    0x000, 0xfff, 0xfd2, 0x2d2, 0, 0, 0, 0,          /* pf1: 0 = see-through */
    0x000, 0x555, 0x833, 0xa54, 0, 0, 0, 0 };        /* pf2: mortar, two brick reds */

int main(void)
{
    Bitmap front, back;
    void *m1, *m2;
    WORD fx = 0, fy = 0, bx = 0, by = 0, x, y;

    if (!sys_init()) return 20;
    m1 = sys_alloc_chip(BM_BYTES(W, H, 2));
    m2 = sys_alloc_chip(BM_BYTES(W, H, 2));
    if (!m1 || !m2) { sys_exit(); return 20; }
    bm_init(&front, m1, W, H, 2);
    bm_init(&back, m2, W, H, 2);

    /* back: a brick wall. Bricks 32 x 16 in colours 2 and 3, mortar in
       colour 1, every other row shifted by half a brick. Written byte by
       byte (bm_plot for 200,000 pixels would take many seconds). */
    for (y = 0; y < H; y++) {
        UBYTE *r0 = bm_row(&back, (UWORD)y, 0), *r1 = bm_row(&back, (UWORD)y, 1);
        WORD row = (WORD)(y / 16), shift = (WORD)((row & 1) ? 2 : 0);   /* in bytes */
        BOOL mortar_line = (BOOL)((y & 15) == 15);
        for (x = 0; x < W / 8; x++) {
            WORD bx = (WORD)(x + shift), brick = (WORD)(bx / 4);
            UBYTE c = (UBYTE)(((brick + row) & 1) ? 2 : 3), p0, p1;
            p0 = (UBYTE)((c & 1) ? 0xff : 0);
            p1 = (UBYTE)((c & 2) ? 0xff : 0);
            if (mortar_line) { p0 = 0xff; p1 = 0; }              /* colour 1 */
            else if ((bx & 3) == 0) {                             /* vertical joint: first pixel */
                p0 = (UBYTE)(p0 | 0x80); p1 = (UBYTE)(p1 & 0x7f);
            }
            r0[x] = p0; r1[x] = p1;
        }
    }
    /* front: one 32x32 ring (colour 2 = plane 1), copied every 64 pixels */
    {
        static ULONG ring[32];
        WORD dx, dy;
        for (dy = 0; dy < 32; dy++)
            for (dx = 0; dx < 32; dx++) {
                WORD d = (WORD)((dx - 16) * (dx - 16) + (dy - 16) * (dy - 16));
                if (d <= 196 && d >= 100) ring[dy] |= 0x80000000UL >> dx;
            }
        for (y = 0; y < H; y += 64)
            for (x = 0; x < W; x += 64)
                for (dy = 0; dy < 32; dy++) {
                    UBYTE *r = bm_row(&front, (UWORD)(y + 16 + dy), 1) + (x + 16) / 8;
                    r[0] = (UBYTE)(ring[dy] >> 24); r[1] = (UBYTE)(ring[dy] >> 16);
                    r[2] = (UBYTE)(ring[dy] >> 8);  r[3] = (UBYTE)ring[dy];
                }
    }
    text_draw(&front, 8, 0, "GFC.AMIGA PLAYFIELDS " VERSION, 3, 0);
    text_draw(&front, 8, 12, "JOY: BACK  FIRE+JOY: FRONT", 1, 0);
    text_draw(&front, 8, 24, "ESC OR HOLD B2 (2 S): QUIT", 1, 0);

    if (!display_init_dual(&front, &back, DISPLAY_HSCROLL)) { sys_exit(); return 20; }
    pal_set(0, palette, 16);
    display_on();

    while (!key_hit(KEY_ESC) && !joy_quit()) {
        UWORD j = joy_read(1);
        WORD *px, *py;
        if (key_down(KEY_LEFT))  j |= JOY_LEFT;
        if (key_down(KEY_RIGHT)) j |= JOY_RIGHT;
        if (key_down(KEY_UP))    j |= JOY_UP;
        if (key_down(KEY_DOWN))  j |= JOY_DOWN;
        if (key_down(KEY_SPACE)) j |= JOY_FIRE;
        px = (j & JOY_FIRE) ? &fx : &bx;
        py = (j & JOY_FIRE) ? &fy : &by;
        if (j & JOY_LEFT  && *px > 0)                *px -= 2;
        if (j & JOY_RIGHT && *px < W - 320)          *px += 2;
        if (j & JOY_UP    && *py > 0)                *py -= 2;
        if (j & JOY_DOWN  && *py < H - (WORD)SCREEN_H) *py += 2;
        display_show_pf(1, &front, (UWORD)fx, (UWORD)fy);
        display_show_pf(2, &back, (UWORD)bx, (UWORD)by);
        sys_wait_vbl();
    }
    sys_exit();
    return 0;
}
