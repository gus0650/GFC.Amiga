/* 01_copper - copper rainbow. Joystick up/down: speed, fire: freeze.
   ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define BANDS 120                    /* one colour change every 2 lines */

static UWORD *colour_word[BANDS];   /* points into the copper list */

static UWORD rainbow(UWORD i)        /* 0..95 -> RGB4 hue wheel */
{
    UWORD s = (UWORD)(i % 16), seg = (UWORD)((i / 16) % 6);
    switch (seg) {
    case 0:  return (UWORD)(0xf00 | (s << 4));          /* red -> yellow */
    case 1:  return (UWORD)(((15 - s) << 8) | 0x0f0);   /* -> green */
    case 2:  return (UWORD)(0x0f0 | s);                 /* -> cyan */
    case 3:  return (UWORD)(((15 - s) << 4) | 0x00f);   /* -> blue */
    case 4:  return (UWORD)((s << 8) | 0x00f);          /* -> magenta */
    default: return (UWORD)(0xf00 | (15 - s));          /* -> red */
    }
}

int main(void)
{
    Bitmap screen;
    void *mem;
    UWORD i, phase = 0, speed = 1;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 1));
    if (!mem) { sys_exit(); return 20; }

    bm_init(&screen, mem, 320, 256, 1);
    display_init(&screen, 0);

    /* add a WAIT + MOVE COLOR00 pair for every band */
    cop_begin(display_cop_user());
    for (i = 0; i < BANDS; i++) {
        cop_wait(COP_SCREEN_Y(i * 2), 0x07);
        colour_word[i] = cop_pos() + 1;
        cop_move(COLOR00, 0);
    }
    cop_wait(COP_SCREEN_Y(BANDS * 2), 0x07);
    cop_move(COLOR00, 0x000);
    cop_end();
    display_on();

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1);
        sys_wait_vbl();
        if ((j & JOY_UP) && speed < 8)  speed++;
        if ((j & JOY_DOWN) && speed > 0) speed--;
        if (!(j & JOY_FIRE)) phase = (UWORD)((phase + speed) % 96);
        for (i = 0; i < BANDS; i++)
            *colour_word[i] = rainbow((UWORD)((i + phase) % 96));
    }

    sys_exit();
    return 0;
}
