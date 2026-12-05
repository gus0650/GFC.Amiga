/* 09_sounds - IFF 8SVX sounds loaded from PROGDIR:data/.
   laser.iff: one-shot, uncompressed. engine.iff: one-shot part + loop
   part, half volume. boom.iff: Fibonacci-delta compressed.
   The screen lists what was loaded (lengths in words) and a checksum of
   the decoded samples.
   Fire: laser (ch 0)   Down: boom (ch 1)   Hold right: engine loop (ch 2)
   ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

static const UWORD palette[4] = { 0x000, 0xfff, 0x888, 0xfc4 };
static const char *names[3] = { "LASER", "ENGINE", "BOOM" };
static const char *files[3] = { DATA_PATH("laser.iff"), DATA_PATH("engine.iff"),
                                DATA_PATH("boom.iff") };

static UWORD checksum(const Sound *s)
{
    ULONG i, n = (ULONG)s->len * 2;
    UWORD sum = 0;
    for (i = 0; i < n; i++) sum = (UWORD)(sum + (UBYTE)s->data[i]);
    return sum;
}

int main(void)
{
    Sound snd[3];
    BOOL ok[3];
    Bitmap screen;
    void *mem;
    UWORD i, prev = 0;
    BOOL engine_on = 0;

    for (i = 0; i < 3; i++)                  /* load while the OS runs */
        ok[i] = iff_load_sound(files[i], &snd[i]);

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 2));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 2);
    display_init(&screen, 0);
    pal_set(0, palette, 4);
    display_on();

    text_draw(&screen, 8, 8, "IFF 8SVX SOUNDS", 3, 0);
    text_draw(&screen, 8, 32, "NAME", 2, 0);
    text_draw(&screen, 64, 32, "LEN", 2, 0);
    text_draw(&screen, 104, 32, "LOOP", 2, 0);
    text_draw(&screen, 168, 32, "PER", 2, 0);
    text_draw(&screen, 200, 32, "VOL", 2, 0);
    text_draw(&screen, 232, 32, "RATE", 2, 0);
    text_draw(&screen, 280, 32, "SUM", 2, 0);
    for (i = 0; i < 3; i++) {
        UWORD y = (UWORD)(48 + i * 12);
        text_draw(&screen, 8, y, names[i], 1, 0);
        if (!ok[i]) { text_draw(&screen, 72, y, "LOAD FAILED", 3, 0); continue; }
        text_number(&screen, 64, y, snd[i].len, 4, 1, 0);
        text_number(&screen, 104, y, snd[i].loop_start, 4, 1, 0);
        text_draw(&screen, 136, y, "+", 2, 0);
        text_number(&screen, 144, y, snd[i].loop_len, 2, 1, 0);
        text_number(&screen, 168, y, snd[i].period, 3, 1, 0);
        text_number(&screen, 200, y, snd[i].volume, 2, 1, 0);
        text_number(&screen, 224, y, snd[i].rate, 5, 1, 0);
        text_number(&screen, 272, y, checksum(&snd[i]), 5, 1, 0);
    }
    text_draw(&screen, 8, 112, "FIRE: LASER   DOWN: BOOM", 2, 0);
    text_draw(&screen, 8, 124, "HOLD RIGHT: ENGINE LOOP", 2, 0);
    text_draw(&screen, 8, 148, "PLAYING:", 2, 0);

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1), pressed = (UWORD)(j & ~prev);
        prev = j;
        if ((pressed & JOY_FIRE) && ok[0]) { sound_play(0, &snd[0]); text_draw(&screen, 80, 148, "LASER ", 3, 0); }
        if ((pressed & JOY_DOWN) && ok[2]) { sound_play(1, &snd[2]); text_draw(&screen, 80, 148, "BOOM  ", 3, 0); }
        if ((j & JOY_RIGHT) && !engine_on && ok[1]) {
            sound_loop(2, &snd[1]); engine_on = 1; text_draw(&screen, 80, 148, "ENGINE", 3, 0);
        }
        if (!(j & JOY_RIGHT) && engine_on) { sfx_stop(2); engine_on = 0; }
        sys_wait_vbl();
    }

    for (i = 0; i < 3; i++) sfx_stop((UBYTE)i);
    sys_exit();
    return 0;
}
