/* 18_copperlist - your own complete copper list with cop_start().
   No display_init: the list sets up the whole screen itself (window,
   fetch, 1 bitplane, its pointer) and changes COLOR00 on every line for
   a full-screen gradient. Two lists, double-buffered: each frame the
   gradient is rebuilt into the list that is not running, then that list
   is started with cop_start() - it takes over at the next frame.
   Up/down: speed. Fire: freeze. ESC: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"
#define LIST_WORDS (32 + 256 * 4 + 16)

static __chip UWORD lists[2][LIST_WORDS];

static UWORD colour(UWORD i)        /* a smooth red-green-blue cycle, 0-191 */
{
    UWORD t = (UWORD)(i % 192), k = (UWORD)(t % 64) / 4, r = 0, g = 0, b = 0;
    if (t < 64)       { r = (UWORD)(15 - k); g = k; }
    else if (t < 128) { g = (UWORD)(15 - k); b = k; }
    else              { b = (UWORD)(15 - k); r = k; }
    return (UWORD)((r << 8) | (g << 4) | b);
}

static void build(UWORD *list, const Bitmap *bm, UWORD phase)
{
    ULONG pt = (ULONG)bm->data;
    UWORD y;
    cop_begin(list);
    cop_move(DIWSTRT, 0x2c81);                 /* window: 320 x SCREEN_H */
    cop_move(DIWSTOP, (UWORD)(((0x2c + SCREEN_H) & 0xff) << 8 | 0xc1));
    cop_move(DDFSTRT, 0x0038);                 /* fetch for 320 lowres pixels */
    cop_move(DDFSTOP, 0x00d0);
    cop_move(BPLCON0, 0x1200);                 /* 1 bitplane, colour on */
    cop_move(BPLCON1, 0);
    cop_move(BPLCON2, 0);
    cop_move(BPL1MOD, 0);
    cop_move(BPL1PTH, (UWORD)(pt >> 16));
    cop_move(BPL1PTH + 2, (UWORD)pt);
    cop_move(COLOR00 + 2, 0xfff);              /* text colour */
    for (y = 0; y < SCREEN_H; y++) {
        cop_wait((UWORD)COP_SCREEN_Y(y), 0);
        cop_move(COLOR00, colour((UWORD)(y + phase)));
    }
    cop_wait((UWORD)COP_SCREEN_Y(SCREEN_H), 0);
    cop_move(COLOR00, 0x000);
    cop_end();
}

int main(void)
{
    Bitmap screen;
    void *mem;
    UWORD phase = 0, speed = 1, back = 0, delay = 0;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 1));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 1);
    text_draw(&screen, 8, 0, "GFC.AMIGA COPPER LIST " VERSION, 1, 0);
    text_draw(&screen, 8, 16, "OWN LIST, STARTED WITH COP_START", 1, 0);
    text_draw(&screen, 8, 28, "COLOR00 CHANGES ON EVERY LINE", 1, 0);
    text_draw(&screen, 8, 172, "U/D: SPEED  FIRE: FREEZE", 1, 0);
    text_draw(&screen, 8, 184, "ESC OR HOLD B2 (2 S): QUIT", 1, 0);
    text_draw(&screen, 8, 52, "SPEED", 1, 0);

    build(lists[0], &screen, 0);
    cop_start(lists[0]);
    display_on();

    while (!key_hit(KEY_ESC) && !joy_quit()) {
        UWORD j = joy_read(1);
        if (key_down(KEY_UP))    j |= JOY_UP;
        if (key_down(KEY_DOWN))  j |= JOY_DOWN;
        if (key_down(KEY_SPACE)) j |= JOY_FIRE;
        if (delay) delay--;
        else if (j & JOY_UP && speed < 8)   { speed++; delay = 10; }
        else if (j & JOY_DOWN && speed > 0) { speed--; delay = 10; }
        text_number(&screen, 64, 52, speed, 1, 1, 0);
        if (!(j & JOY_FIRE)) phase = (UWORD)(phase + speed);

        back ^= 1;
        build(lists[back], &screen, phase);   /* the other list is still running */
        cop_start(lists[back]);               /* used from the next frame on */
        sys_wait_vbl();
    }
    sys_exit();
    return 0;
}
