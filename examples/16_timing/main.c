/* 16_timing - frame timing.
   - sys_vbl_hook: a function that runs in the vertical blank interrupt.
     Here it counts frames on its own; its count must match sys_frame_count.
   - sys_wait_line: the CPU waits for raster lines and changes COLOR00 on
     each one: raster bars without a copper list. Up/down moves the bars.
   - sys_frame_count / sys_frame_rate: seconds since start.
   Fire: freeze the bars. ESC: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"

static const UWORD palette[4] = { 0x000, 0xfff, 0x888, 0x2d2 };
static const UWORD bar[16] = { 0x100, 0x300, 0x500, 0x800, 0xa20, 0xc40, 0xe70, 0xfb0,
                               0xfb0, 0xe70, 0xc40, 0xa20, 0x800, 0x500, 0x300, 0x100 };
static volatile ULONG hook_count;

static void my_hook(void) { hook_count++; }   /* keep it short: runs in the interrupt */

int main(void)
{
    Bitmap screen;
    void *mem;
    WORD top = 120, phase = 0;
    UWORD i, j;
    ULONG start;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 2));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 2);
    display_init(&screen, 0);
    pal_set(0, palette, 4);
    display_on();

    text_draw(&screen, 8, 0, "GFC.AMIGA TIMING " VERSION, 3, 0);
    text_draw(&screen, 8, 16, "HOOK COUNT", 1, 0);
    text_draw(&screen, 8, 28, "FRAME COUNT", 1, 0);
    text_draw(&screen, 8, 40, "SECONDS", 1, 0);
    text_draw(&screen, 8, 52, "SAME COUNT", 1, 0);
    text_draw(&screen, 8, 220, "U/D: MOVE BARS  FIRE: FREEZE", 2, 0);
    text_draw(&screen, 8, 232, "ESC OR HOLD B2 (2 S): QUIT", 2, 0);

    sys_vbl_hook = my_hook;
    hook_count = 0;
    start = sys_frame_count;
    while (!key_hit(KEY_ESC) && !joy_quit()) {
        UWORD jy = joy_read(1);
        ULONG frames = sys_frame_count - start, hooks = hook_count;
        if ((jy & JOY_UP || key_down(KEY_UP)) && top > 70)  top--;
        if ((jy & JOY_DOWN || key_down(KEY_DOWN)) && top < 150) top++;
        if (!(jy & JOY_FIRE) && !key_down(KEY_SPACE)) phase++;

        text_number(&screen, 112, 16, hooks, 6, 3, 0);
        text_number(&screen, 112, 28, frames, 6, 3, 0);
        text_number(&screen, 112, 40, frames / sys_frame_rate(), 4, 3, 0);
        text_draw(&screen, 112, 52, (hooks == frames || hooks == frames + 1) ? "YES" : "NO ", 3, 0);

        /* raster bars: three bars of 16 lines, 20 lines apart, bouncing
           together; top to bottom, because the beam only goes down */
        for (i = 0; i < 3; i++) {
            WORD b = (WORD)((phase >> 1) & 31), y;
            if (b > 15) b = (WORD)(31 - b);
            y = (WORD)(top + i * 20 + b);
            for (j = 0; j < 16; j++) {
                sys_wait_line((UWORD)COP_SCREEN_Y(y + j));
                REGW(COLOR00) = bar[j];
            }
            sys_wait_line((UWORD)COP_SCREEN_Y(y + 16));
            REGW(COLOR00) = 0x000;
        }
        sys_wait_vbl();
    }
    sys_vbl_hook = NULL;
    sys_exit();
    return 0;
}
