/* 21_mouse - the mouse in port 1.
   mouse_update() once per frame; mouse_x / mouse_y move an arrow pointer
   (a vsprite), mouse_dx / mouse_dy show the movement of this frame.
   Left button: draw. Right button: next colour. Middle button: clear.
   ESC, or button 2 on a joystick in port 2 held for 2 s: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"
#define DEPTH 3
#define TOP 40                                 /* drawing area starts here */

static const UWORD palette[8] = { 0x000, 0xfff, 0xe22, 0xfd2, 0x2d2, 0x2ae, 0xc4e, 0x777 };
static const UWORD arrow_colours[3] = { 0xfff, 0x000, 0x888 };

/* 16-line arrow: plane 0 = white inside, plane 1 = black outline */
static const UWORD arrow_shape[16] = {
    0x8000, 0xc000, 0xa000, 0x9000, 0x8800, 0x8400, 0x8200, 0x8100,
    0x8780, 0x9400, 0xb400, 0xc200, 0x8200, 0x0100, 0x0100, 0x0000 };
static const UWORD arrow_fill[16] = {
    0x0000, 0x0000, 0x4000, 0x6000, 0x7000, 0x7800, 0x7c00, 0x7e00,
    0x7800, 0x6800, 0x4800, 0x0c00, 0x0c00, 0x0000, 0x0000, 0x0000 };
static UWORD arrow_img[16 * 2];

static void line(Bitmap *bm, WORD x0, WORD y0, WORD x1, WORD y1, UBYTE c)
{   /* Bresenham, clipped to the drawing area */
    WORD dx = (WORD)(x1 > x0 ? x1 - x0 : x0 - x1), sx = (WORD)(x0 < x1 ? 1 : -1);
    WORD dy = (WORD)(y1 > y0 ? y0 - y1 : y1 - y0), sy = (WORD)(y0 < y1 ? 1 : -1);
    WORD err = (WORD)(dx + dy), e2;
    for (;;) {
        if (y0 >= TOP) bm_plot(bm, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        e2 = (WORD)(2 * err);                  /* once, before either step */
        if (e2 >= dy) { err = (WORD)(err + dy); x0 = (WORD)(x0 + sx); }
        if (e2 <= dx) { err = (WORD)(err + dx); y0 = (WORD)(y0 + sy); }
    }
}

static void clear_area(Bitmap *bm)
{
    blit_clear(bm, 0, TOP, 320, (UWORD)(SCREEN_H - TOP));
    blit_wait();
}

static void button_state(Bitmap *bm, UWORD x, const char *name, BOOL down)
{
    text_draw(bm, x, 24, name, 1, 0);
    text_draw(bm, (UWORD)(x + 48), 24, down ? "DOWN" : "-   ", 4, 0);
}

int main(void)
{
    Bitmap screen;
    void *mem;
    VSprite pointer;
    UWORD i;
    UBYTE colour = 2;
    BOOL right_was = 0, middle_was = 0, drawing = 0;
    WORD lx = 0, ly = 0;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, DEPTH));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, DEPTH);
    display_init(&screen, 0);
    pal_set(0, palette, 8);
    pal_set(17, arrow_colours, 3);
    display_on();

    for (i = 0; i < 16; i++) {                 /* white fill, black outline */
        arrow_img[i * 2]     = arrow_fill[i];
        arrow_img[i * 2 + 1] = arrow_shape[i];
    }
    spr_mux_init(0, 8);
    vspr_init(&pointer, arrow_img, 16);
    spr_mux_add(&pointer);

    text_draw(&screen, 8, 0, "GFC.AMIGA MOUSE " VERSION, 4, 0);
    text_draw(&screen, 8, 12, "X", 1, 0);   text_draw(&screen, 64, 12, "Y", 1, 0);
    text_draw(&screen, 120, 12, "DX", 1, 0); text_draw(&screen, 184, 12, "DY", 1, 0);
    text_draw(&screen, 248, 12, "COLOUR", 1, 0);
    text_draw(&screen, 8, (UWORD)(SCREEN_H - 10), "L: DRAW  R: COLOUR  M: CLEAR", 7, TEXT_TRANSPARENT);

    mouse_update();                             /* first call: starts in the middle */
    while (!key_hit(KEY_ESC) && !joy_quit()) {
        BOOL l, r, m;
        mouse_update();
        l = mouse_left(); r = mouse_right(); m = mouse_middle();

        if (l) {                                /* draw from the last position */
            if (!drawing) { lx = mouse_x; ly = mouse_y; }
            line(&screen, lx, ly, mouse_x, mouse_y, colour);
            lx = mouse_x; ly = mouse_y;
        }
        drawing = l;
        if (r && !right_was) colour = (UBYTE)(colour < 6 ? colour + 1 : 2);
        if (m && !middle_was) {
            clear_area(&screen);
            text_draw(&screen, 8, (UWORD)(SCREEN_H - 10), "L: DRAW  R: COLOUR  M: CLEAR", 7, TEXT_TRANSPARENT);
        }
        right_was = r; middle_was = m;

        text_number(&screen, 24, 12, (ULONG)mouse_x, 3, 4, 0);
        text_number(&screen, 80, 12, (ULONG)mouse_y, 3, 4, 0);
        text_draw(&screen, 144, 12, mouse_dx < 0 ? "-" : " ", 4, 0);
        text_number(&screen, 152, 12, (ULONG)(mouse_dx < 0 ? -mouse_dx : mouse_dx), 3, 4, 0);
        text_draw(&screen, 208, 12, mouse_dy < 0 ? "-" : " ", 4, 0);
        text_number(&screen, 216, 12, (ULONG)(mouse_dy < 0 ? -mouse_dy : mouse_dy), 3, 4, 0);
        text_draw(&screen, 304, 12, " ", 0, colour);          /* colour sample */
        button_state(&screen, 8, "LEFT", l);
        button_state(&screen, 112, "RIGHT", r);
        button_state(&screen, 216, "MID", m);

        pointer.x = mouse_x; pointer.y = mouse_y;   /* arrow tip = top left of the sprite */
        spr_mux_update();
        sys_wait_vbl();
    }
    sys_exit();
    return 0;
}
