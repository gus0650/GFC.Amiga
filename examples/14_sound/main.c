/* 14_sound - four looping tones, one per Paula channel.
   Joystick left/right: pick a channel. Up/down: its volume (sfx_volume).
   Fire: channel on/off (sfx_loop / sfx_stop). Button 2: all on,
   button 3: all off. Hold button 2 for 2 s or ESC: quit.
   Keyboard: cursor keys, SPACE. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"

static const UWORD palette[8] = { 0x000, 0xfff, 0x666, 0x2d2, 0xe22, 0xfd2, 0x24c, 0x334 };
static const UWORD notes[4] = { 262, 330, 392, 523 };   /* C E G C: a chord */
static const char *names[4] = { "CH0 C4", "CH1 E4", "CH2 G4", "CH3 C5" };

static __chip BYTE wave[32];
static UBYTE vol[4] = { 32, 32, 32, 32 };
static BOOL on[4];

static void box(Bitmap *bm, UWORD x, UWORD y, UWORD w, UWORD h, UBYTE c)
{
    UWORD r, b, p;
    for (r = y; r < y + h; r++)
        for (p = 0; p < bm->depth; p++) {
            UBYTE *row = bm_row(bm, r, p) + x / 8;
            for (b = 0; b < w / 8; b++) row[b] = (UBYTE)((c & (1 << p)) ? 0xff : 0);
        }
}

static void start(UBYTE ch)
{   /* 32-byte wave = one period; the sample rate gives the pitch */
    sfx_loop(ch, wave, 16, AUDIO_PERIOD((ULONG)notes[ch] * 32), vol[ch]);
    on[ch] = 1;
}

static void stop(UBYTE ch) { sfx_stop(ch); on[ch] = 0; }

static void draw_channel(Bitmap *bm, UBYTE ch, BOOL sel)
{
    UWORD x = (UWORD)(24 + ch * 72), h = (UWORD)(vol[ch] * 2);
    box(bm, x, 48, 40, 128 - h, 7);                          /* empty part */
    box(bm, x, (UWORD)(176 - h), 40, h, on[ch] ? 3 : 2);     /* volume bar */
    text_draw(bm, x, 184, names[ch], (UBYTE)(sel ? 5 : 1), 0);
    text_number(bm, (UWORD)(x + 8), 196, vol[ch], 2, 1, 0);
    text_draw(bm, (UWORD)(x + 8), 208, on[ch] ? "ON " : "OFF", (UBYTE)(on[ch] ? 3 : 4), 0);
}

int main(void)
{
    Bitmap screen;
    void *mem;
    UWORD i, prev = 0xffff, delay = 0;
    UBYTE sel = 0, ch;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 3));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 3);
    display_init(&screen, 0);
    pal_set(0, palette, 8);
    display_on();

    for (i = 0; i < 32; i++)                     /* triangle wave, softer than square */
        wave[i] = (BYTE)(i < 16 ? -96 + i * 12 : 96 - (i - 16) * 12);
    for (ch = 0; ch < 4; ch++) start(ch);

    text_draw(&screen, 8, 0, "GFC.AMIGA SOUND " VERSION, 3, 0);
    text_draw(&screen, 8, 16, "4 CHANNELS, ONE LOOPING TONE EACH", 2, 0);
    text_draw(&screen, 8, 224, "L/R: CHANNEL  U/D: VOLUME  FIRE: ON/OFF", 2, 0);
    text_draw(&screen, 8, 236, "B2: ALL ON  B3: ALL OFF", 2, 0);
    text_draw(&screen, 8, 246, "HOLD B2 (2 S) OR ESC: QUIT", 2, 0);
    for (ch = 0; ch < 4; ch++) draw_channel(&screen, ch, ch == sel);

    while (!key_hit(KEY_ESC) && !joy_quit()) {
        UWORD j = joy_read(1), edge = (UWORD)(j & ~prev);
        UBYTE old = sel;
        BOOL redraw = 0;
        if (key_down(KEY_UP))    j |= JOY_UP;
        if (key_down(KEY_DOWN))  j |= JOY_DOWN;
        if (key_hit(KEY_LEFT))   edge |= JOY_LEFT;
        if (key_hit(KEY_RIGHT))  edge |= JOY_RIGHT;
        if (key_hit(KEY_SPACE))  edge |= JOY_FIRE;

        if (edge & JOY_LEFT  && sel > 0) sel--;
        if (edge & JOY_RIGHT && sel < 3) sel++;
        if (edge & JOY_FIRE) { if (on[sel]) stop(sel); else start(sel); redraw = 1; }
        if (edge & JOY_FIRE2) { for (ch = 0; ch < 4; ch++) { if (!on[ch]) start(ch); draw_channel(&screen, ch, ch == sel); } }
        if (edge & JOY_FIRE3) { for (ch = 0; ch < 4; ch++) { if (on[ch]) stop(ch); draw_channel(&screen, ch, ch == sel); } }
        if (delay) delay--;
        else if (j & JOY_UP && vol[sel] < 64)  { vol[sel]++; sfx_volume(sel, vol[sel]); delay = 2; redraw = 1; }
        else if (j & JOY_DOWN && vol[sel] > 0) { vol[sel]--; sfx_volume(sel, vol[sel]); delay = 2; redraw = 1; }

        if (sel != old) { draw_channel(&screen, old, 0); redraw = 1; }
        if (redraw) draw_channel(&screen, sel, 1);
        prev = joy_read(1);
        sys_wait_vbl();
    }
    for (ch = 0; ch < 4; ch++) sfx_stop(ch);
    sys_exit();
    return 0;
}
