/* 19_playfields - dual playfield with display_show_pf().
   Two independent 2-plane bitmaps, 640 x 320 each:
   playfield 1 in front (colours 0-3): a grid of rings,
   playfield 2 behind (colours 8-11): diagonal stripes.
   Joystick moves the back playfield, hold fire to move the front one.
   Each is positioned with display_show_pf(pf, bm, x, y). ESC: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.1"
#define W 640
#define H 320

static const UWORD palette[16] = {
    0x000, 0xfff, 0xfd2, 0x2d2, 0, 0, 0, 0,          /* pf1: 0 = see-through */
    0x000, 0x24c, 0x348, 0x135, 0, 0, 0, 0 };        /* pf2 */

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

    /* back: diagonal stripes in colours 1-3. Row y is the pattern of
       row 0 moved by y pixels; the pattern repeats every 96 pixels, so
       one table of 96 + W colours covers every row. Written byte by byte:
       bm_plot for 200,000 pixels would take many seconds. */
    {
        static UBYTE pat[96 + W];
        UWORD d, bit;
        for (d = 0; d < 96 + W; d++)
            pat[d] = (UBYTE)(((d & 31) < 20) ? 1 + (d / 32) % 3 : 0);
        for (y = 0; y < H; y++) {
            const UBYTE *src = pat + (y % 96);
            UBYTE *r0 = bm_row(&back, (UWORD)y, 0), *r1 = bm_row(&back, (UWORD)y, 1);
            for (x = 0; x < W; x += 8) {
                UBYTE p0 = 0, p1 = 0;
                for (bit = 0; bit < 8; bit++) {
                    UBYTE c = src[x + bit];
                    p0 = (UBYTE)((p0 << 1) | (c & 1));
                    p1 = (UBYTE)((p1 << 1) | (c >> 1));
                }
                r0[x / 8] = p0; r1[x / 8] = p1;
            }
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
    text_draw(&front, 8, 24, "ESC: QUIT", 1, 0);

    if (!display_init_dual(&front, &back, DISPLAY_HSCROLL)) { sys_exit(); return 20; }
    pal_set(0, palette, 16);
    display_on();

    while (!key_hit(KEY_ESC)) {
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
