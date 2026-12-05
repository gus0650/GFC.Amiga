/* 05_sound - sound effects made in code, one per Paula channel.
   Fire: laser (ch 0), up: jump (ch 1), down: explosion (ch 2),
   left/right: looping tone on ch 3 while held.
   ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define LASER_LEN 2048
#define JUMP_LEN  2048
#define BOOM_LEN  6000
#define TONE_LEN  32
#define AUD3PER   0x0d6

static const UWORD channel_colour[4] = { 0xf22, 0x2f2, 0xfa0, 0x22f };

int main(void)
{
    Bitmap screen;
    void *mem;
    BYTE *laser, *jump, *boom, *tone;
    UWORD i, prev = 0, flash[4] = { 0, 0, 0, 0 };
    BOOL tone_on = 0;

    if (!sys_init()) return 20;
    mem   = sys_alloc_chip(BM_BYTES(320, 256, 1));
    laser = (BYTE *)sys_alloc_chip(LASER_LEN);
    jump  = (BYTE *)sys_alloc_chip(JUMP_LEN);
    boom  = (BYTE *)sys_alloc_chip(BOOM_LEN);
    tone  = (BYTE *)sys_alloc_chip(TONE_LEN);
    if (!mem || !laser || !jump || !boom || !tone) { sys_exit(); return 20; }

    /* laser: square wave, period growing -> falling pitch, fading */
    for (i = 0; i < LASER_LEN; i++) {
        UWORD per = (UWORD)(4 + i / 64);
        WORD amp = (WORD)(100 - i / 21);
        laser[i] = (BYTE)(((i / per) & 1) ? amp : -amp);
    }
    /* jump: triangle wave, period shrinking -> rising pitch */
    for (i = 0; i < JUMP_LEN; i++) {
        WORD per = (WORD)(40 - i / 64);
        WORD ph = (WORD)(i % per);
        WORD tri = (WORD)(ph < per / 2 ? ph : per - ph);
        jump[i] = (BYTE)(tri * 200 / per - 50);
    }
    /* explosion: noise with a falling envelope */
    for (i = 0; i < BOOM_LEN; i++) {
        LONG n = (LONG)(sys_rand() & 0xff) - 128;
        boom[i] = (BYTE)(n * (LONG)(BOOM_LEN - i) / BOOM_LEN);
    }
    /* tone: one cycle of a square wave, looped */
    for (i = 0; i < TONE_LEN; i++)
        tone[i] = (BYTE)(i < TONE_LEN / 2 ? 50 : -50);

    bm_init(&screen, mem, 320, 256, 1);
    display_init(&screen, 0);
    display_on();

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1), pressed = (UWORD)(j & ~prev);
        UWORD c, col = 0;
        prev = j;
        sys_wait_vbl();

        if (pressed & JOY_FIRE) {
            sfx_play(0, laser, LASER_LEN / 2, AUDIO_PERIOD(16000), 64);
            flash[0] = 8;
        }
        if (pressed & JOY_UP) {
            sfx_play(1, jump, JUMP_LEN / 2, AUDIO_PERIOD(16000), 64);
            flash[1] = 8;
        }
        if (pressed & JOY_DOWN) {
            sfx_play(2, boom, BOOM_LEN / 2, AUDIO_PERIOD(11000), 64);
            flash[2] = 12;
        }

        if (j & (JOY_LEFT | JOY_RIGHT)) {
            UWORD per = (UWORD)((j & JOY_LEFT) ? 300 : 200);
            if (!tone_on) {
                sfx_loop(3, tone, TONE_LEN / 2, per, 40);
                tone_on = 1;
            }
            REGW(AUD3PER) = per;                 /* change pitch live */
            flash[3] = 2;
        } else if (tone_on) {
            sfx_stop(3);
            tone_on = 0;
        }

        for (c = 0; c < 4; c++)
            if (flash[c]) { flash[c]--; col = channel_colour[c]; }
        REGW(COLOR00) = col;
    }

    for (i = 0; i < 4; i++) sfx_stop((UBYTE)i);
    sys_exit();
    return 0;
}
