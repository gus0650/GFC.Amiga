/* 11_modes - 6-plane modes. First Extra Half-Brite: 64 colour bars drawn
   in code (32 palette colours + their half-bright copies). Fire switches
   to a HAM picture loaded from PROGDIR:data/ham.iff; its CAMG chunk makes
   display_init choose HAM by itself.
   Fire: switch.  ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

int main(void)
{
    Bitmap ehb, ham;
    UWORD hampal[32], nham = 0, pal[32], i, x, y, p, prev = 0, mode = 0;
    BOOL ham_ok;
    void *mem;

    ham_ok = iff_load(DATA_PATH("ham.iff"), &ham, hampal, &nham);   /* before sys_init */

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 6));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&ehb, mem, 320, 256, 6);
    for (y = 24; y < 160; y++)                     /* 64 bars, 5 px each */
        for (x = 0; x < 320; x++) {
            UWORD c = (UWORD)(x / 5);
            for (p = 0; p < 6; p++)
                if (c & (1 << p)) bm_row(&ehb, y, p)[x >> 3] |= (UBYTE)(0x80 >> (x & 7));
        }
    for (i = 0; i < 32; i++)                       /* a colour wheel in 32 steps */
        pal[i] = (UWORD)(i < 11 ? (0xf00 | ((i * 3 / 2) << 4)) :
                         i < 22 ? (((21 - i) * 3 / 2) << 8 | 0x0f0 | (i - 11)) :
                                  (0x00f | ((i - 22) * 3 / 2) << 8));
    pal[0] = 0x000; pal[1] = 0xfff;
    text_draw(&ehb, 8, 176, "EHB: 64 COLOURS (32 + HALF-BRITE)", 1, 0);
    text_draw(&ehb, 8, 192, sys_is_ntsc() ? "NTSC, 200 LINES" : "PAL, 256 LINES", 1, 0);
    text_draw(&ehb, 8, 208, ham_ok ? "FIRE: HAM PICTURE" : "HAM.IFF FAILED TO LOAD", 1, 0);

    display_init(&ehb, 0);
    pal_set(0, pal, 32);
    display_on();

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1);
        if ((j & ~prev & JOY_FIRE) && ham_ok) {
            mode ^= 1;
            if (mode) { display_init(&ham, 0); pal_set(0, hampal, nham); }
            else      { display_init(&ehb, 0); pal_set(0, pal, 32); }
        }
        prev = j;
        sys_wait_vbl();
    }

    sys_exit();
    return 0;
}
