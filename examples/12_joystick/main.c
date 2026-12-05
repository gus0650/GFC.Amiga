/* 12_joystick - shows everything the input functions report.
   Both ports: the four directions and all three buttons (JOY_FIRE,
   JOY_FIRE2, JOY_FIRE3). With a mouse in port 1 the directions show
   mouse movement noise - that's normal. Also the left mouse button and
   a few keys (key_down). ESC or button 2 held for 2 s: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"

static const UWORD palette[8] = { 0x000, 0xfff, 0x666, 0x2d2, 0xe22, 0xfd2, 0x24c, 0x334 };

/* filled box; x and w in whole bytes (multiples of 8 pixels) */
static void box(Bitmap *bm, UWORD x, UWORD y, UWORD w, UWORD h, UBYTE c)
{
    UWORD r, b, p;
    for (r = y; r < y + h; r++)
        for (p = 0; p < bm->depth; p++) {
            UBYTE *row = bm_row(bm, r, p) + x / 8;
            for (b = 0; b < w / 8; b++) row[b] = (UBYTE)((c & (1 << p)) ? 0xff : 0);
        }
}

/* one port: a cross of 5 boxes (centre = fire) + B2/B3 boxes */
static void draw_port(Bitmap *bm, UWORD x0, UWORD y0, UWORD j)
{
    box(bm, x0 + 24, y0,      16, 16, (j & JOY_UP)    ? 3 : 7);
    box(bm, x0 + 24, y0 + 40, 16, 16, (j & JOY_DOWN)  ? 3 : 7);
    box(bm, x0,      y0 + 20, 16, 16, (j & JOY_LEFT)  ? 3 : 7);
    box(bm, x0 + 48, y0 + 20, 16, 16, (j & JOY_RIGHT) ? 3 : 7);
    box(bm, x0 + 24, y0 + 20, 16, 16, (j & JOY_FIRE)  ? 4 : 7);
    box(bm, x0 + 80, y0 + 8,  16, 16, (j & JOY_FIRE2) ? 5 : 7);
    box(bm, x0 + 80, y0 + 32, 16, 16, (j & JOY_FIRE3) ? 6 : 7);
}

static void key_line(Bitmap *bm, UWORD y, const char *name, UBYTE code)
{
    text_draw(bm, 176, y, name, 1, 0);
    text_draw(bm, 264, y, key_down(code) ? "DOWN" : "-   ", 3, 0);
}

int main(void)
{
    Bitmap screen;
    void *mem;
    UWORD j0 = 0xffff, j1 = 0xffff;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 3));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 3);
    display_init(&screen, 0);
    pal_set(0, palette, 8);
    display_on();

    text_draw(&screen, 8, 0, "GFC.AMIGA JOYSTICK " VERSION, 3, 0);
    text_draw(&screen, 8, 24, "PORT 1 (MOUSE)", 1, 0);
    text_draw(&screen, 8, 112, "PORT 2 (JOY)", 1, 0);
    text_draw(&screen, 112, 52, "B2", 2, 0);  text_draw(&screen, 112, 76, "B3", 2, 0);
    text_draw(&screen, 112, 140, "B2", 2, 0); text_draw(&screen, 112, 164, "B3", 2, 0);
    text_draw(&screen, 8, 200, "GREEN: DIRECTION  RED: FIRE", 2, 0);
    text_draw(&screen, 8, 210, "YELLOW: BUTTON 2  BLUE: BUTTON 3", 2, 0);
    text_draw(&screen, 8, 230, "ESC OR HOLD B2 (2 S): QUIT", 2, 0);
    text_draw(&screen, 176, 24, "KEYBOARD", 1, 0);

    while (!key_hit(KEY_ESC) && !joy_quit()) {
        UWORD a = joy_read(0), b = joy_read(1);
        if (a != j0) { draw_port(&screen, 8, 40, a);  j0 = a; }
        if (b != j1) { draw_port(&screen, 8, 128, b); j1 = b; }
        text_draw(&screen, 176, 40, "LEFT MOUSE", 1, 0);
        text_draw(&screen, 264, 40, mouse_left() ? "DOWN" : "-   ", 3, 0);
        key_line(&screen, 56, "SPACE", KEY_SPACE);
        key_line(&screen, 68, "RETURN", KEY_RETURN);
        key_line(&screen, 80, "CRSR UP", KEY_UP);
        key_line(&screen, 92, "CRSR DOWN", KEY_DOWN);
        key_line(&screen, 104, "CRSR LEFT", KEY_LEFT);
        key_line(&screen, 116, "CRSR RIGHT", KEY_RIGHT);
        key_line(&screen, 128, "F1", KEY_F1);
        sys_wait_vbl();
    }
    sys_exit();
    return 0;
}
