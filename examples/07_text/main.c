/* 07_text - text with the built-in 8x8 font: the whole character set,
   colours, opaque and transparent text, and a score that counts up.
   Fire: +100 points.  ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

static const UWORD palette[16] = {
    0x000, 0xfff, 0x888, 0x444, 0xf00, 0xf80, 0xff0, 0x0f0,
    0x0ff, 0x08f, 0x00f, 0x80f, 0xf0f, 0x225, 0x447, 0xfc8
};

int main(void)
{
    Bitmap screen;
    void *mem;
    char line[33];
    UWORD i, c, y;
    ULONG score = 0, t = 0;
    BOOL fire_was = 0;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 4));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 4);
    display_init(&screen, 0);
    pal_set(0, palette, 16);
    display_on();

    /* title bar: opaque text on colour 13 */
    text_draw(&screen, 0, 0, "                                        ", 1, 13);
    text_draw(&screen, 8, 0, "GFC.AMIGA TEXT DEMO", 15, 13);

    /* the whole character set, 32 per line */
    text_draw(&screen, 8, 16, "CHARACTER SET:", 2, 0);
    for (y = 0; y < 2; y++) {
        for (i = 0; i < 32; i++) line[i] = (char)(32 + y * 32 + i);
        line[32] = 0;
        text_draw(&screen, 32, (UWORD)(28 + y * 10), line, 1, 0);
    }
    text_draw(&screen, 8, 52, "lower case is drawn as upper case.", 2, 0);

    /* colours */
    for (c = 1; c < 16; c++) {
        char name[3];
        name[0] = (char)('0' + c / 10);
        name[1] = (char)('0' + c % 10);
        name[2] = 0;
        text_draw(&screen, (UWORD)(8 + ((c - 1) % 5) * 64), (UWORD)(72 + ((c - 1) / 5) * 10),
                  "COL", (UBYTE)c, 0);
        text_draw(&screen, (UWORD)(32 + ((c - 1) % 5) * 64), (UWORD)(72 + ((c - 1) / 5) * 10),
                  name, (UBYTE)c, 0);
    }

    /* opaque vs transparent over stripes */
    for (y = 112; y < 140; y++)
        for (i = 0; i < 40; i++) {
            UWORD p;
            for (p = 0; p < 4; p++)
                bm_row(&screen, y, p)[i] = (UBYTE)((((y >> 2) & 1) ? 3 : 14) & (1 << p) ? 0xff : 0);
        }
    text_draw(&screen, 16, 116, "OPAQUE: CELLS FILLED WITH BG", 6, 0);
    text_draw(&screen, 16, 128, "TRANSPARENT: STRIPES SHOW", 6, TEXT_TRANSPARENT);

    /* live numbers */
    text_draw(&screen, 8, 160, "SCORE", 1, 0);
    text_draw(&screen, 8, 176, "FRAME", 2, 0);
    text_draw(&screen, 8, 192, "LIVES 3   LEVEL 01", 7, 0);
    text_draw(&screen, 8, 232, "FIRE: +100   ESC/HOLD B2: QUIT", 2, 0);
    text_draw(&screen, 8, 144, sys_is_pal() ? "DISPLAY: PAL, 256 LINES, 50 HZ" : "DISPLAY: NTSC, 200 LINES, 60 HZ", 8, 0);

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        BOOL fire = (joy_read(1) & JOY_FIRE) != 0;
        if (fire && !fire_was) score += 100;
        fire_was = fire;
        score += 1;
        t++;
        text_number(&screen, 64, 160, score, 6, 6, 0);   /* opaque: no clearing */
        text_number(&screen, 64, 176, t, 8, 8, 0);
        sys_wait_vbl();
    }

    sys_exit();
    return 0;
}
