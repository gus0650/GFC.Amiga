/* 17_os - the OS while the game runs.
   - sys_is_taken: is the machine ours (TAKEN) or does AmigaOS run (OS)?
   - file_load during the game: hands the machine to the OS for the load
     and takes it back. Loads data/pal.iff and shows its size and the
     first four bytes ("FORM").
   - sys_os_resume / sys_os_pause: give the OS 2 seconds, e.g. for disk
     access of your own. The game screen stays; sys_frame_count keeps
     counting.
   Fire: file_load. Joystick down or RETURN: resume the OS for 2 s.
   Hold button 2 for 2 s or ESC: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"

static const UWORD palette[4] = { 0x000, 0xfff, 0x888, 0x2d2 };

int main(void)
{
    Bitmap screen;
    void *mem;
    UWORD prev = 0, loads = 0;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 2));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 2);
    display_init(&screen, 0);
    pal_set(0, palette, 4);
    display_on();

    text_draw(&screen, 8, 0, "GFC.AMIGA OS " VERSION, 3, 0);
    text_draw(&screen, 8, 16, "SYS_IS_TAKEN", 1, 0);
    text_draw(&screen, 8, 40, "FILE_LOAD PAL.IFF", 1, 0);
    text_draw(&screen, 8, 52, "  LOADS", 2, 0);
    text_draw(&screen, 8, 64, "  SIZE", 2, 0);
    text_draw(&screen, 8, 76, "  FIRST 4 BYTES", 2, 0);
    text_draw(&screen, 8, 100, "OS RESUMED FOR", 1, 0);
    text_draw(&screen, 8, 220, "FIRE: FILE_LOAD", 2, 0);
    text_draw(&screen, 8, 232, "DOWN/RETURN: OS FOR 2 S", 2, 0);
    text_draw(&screen, 8, 244, "HOLD B2 (2 S) OR ESC: QUIT", 2, 0);

    while (!key_hit(KEY_ESC) && !joy_quit()) {
        UWORD j = joy_read(1), edge = (UWORD)(j & ~prev);
        prev = j;
        if (key_hit(KEY_SPACE))  edge |= JOY_FIRE;
        if (key_hit(KEY_RETURN)) edge |= JOY_DOWN;

        if (edge & JOY_FIRE) {
            ULONG size = 0;
            UBYTE *p = (UBYTE *)file_load(DATA_PATH("pal.iff"), &size, MEM_ANY);
            loads++;
            text_number(&screen, 152, 52, loads, 3, 3, 0);
            if (p) {
                char s[5];
                s[0] = (char)p[0]; s[1] = (char)p[1]; s[2] = (char)p[2]; s[3] = (char)p[3]; s[4] = 0;
                text_number(&screen, 152, 64, size, 5, 3, 0);
                text_draw(&screen, 152, 76, s, 3, 0);
                sys_free(p);
            } else
                text_draw(&screen, 152, 64, "FAILED", 3, 0);
        }
        if (edge & JOY_DOWN) {
            ULONG f0 = sys_frame_count;
            sys_os_resume();
            text_draw(&screen, 152, 16, sys_is_taken() ? "TAKEN" : "OS   ", 3, 0);
            while (sys_frame_count - f0 < 2UL * sys_frame_rate())
                ;                               /* the OS multitasks meanwhile */
            sys_os_pause();
            text_number(&screen, 152, 100, sys_frame_count - f0, 3, 3, 0);
            text_draw(&screen, 184, 100, "FRAMES", 3, 0);
        }
        text_draw(&screen, 152, 16, sys_is_taken() ? "TAKEN" : "OS   ", 3, 0);
        sys_wait_vbl();
    }
    sys_exit();
    return 0;
}
