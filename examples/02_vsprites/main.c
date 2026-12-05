/* 02_vsprites - 24 balls + a player ship on 8 hardware sprites using the
   multiplexer. Touch a ball: pixel-exact collision, flash and a beep.
   Joystick: move. ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define LANES     4
#define PER_LANE  6
#define NBALLS    (LANES * PER_LANE)

static UWORD ball_img[16 * 2];
static UWORD ship_img[16 * 2];
static VSprite balls[NBALLS], ship;
static WORD  hidden[NBALLS];
static BYTE  wobble[64];

static const UWORD palette[] = { 0x000, 0xfff };
static const UWORD spr_colours[3] = { 0xf80, 0xc20, 0xfe8 };

/* set pixel x (0-15) on line y of a 16-wide sprite image to colour c (0-3) */
static void spr_pixel(UWORD *img, UWORD x, UWORD y, UWORD c)
{
    UWORD bit = (UWORD)(0x8000 >> x);
    if (c & 1) img[y * 2] |= bit;
    if (c & 2) img[y * 2 + 1] |= bit;
}

static void make_images(void)
{
    WORD x, y;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            WORD dx = (WORD)(x - 7), dy = (WORD)(y - 7);
            WORD d = (WORD)(dx * dx + dy * dy);
            if (d < 50) spr_pixel(ball_img, (UWORD)x, (UWORD)y, d < 6 ? 3 : (d > 36 ? 1 : 2));
            /* ship: a triangle pointing up */
            if (y >= 2 && y <= 14 && (x - 7 <= (y - 2) / 2) && (7 - x <= (y - 2) / 2))
                spr_pixel(ship_img, (UWORD)x, (UWORD)y, y > 11 ? 1 : 3);
        }
}

static BYTE *make_beep(void)           /* short square wave in chip RAM */
{
    BYTE *s = (BYTE *)sys_alloc_chip(512);
    UWORD i;
    if (s)
        for (i = 0; i < 512; i++) s[i] = (BYTE)((i & 16) ? 60 : -60);
    return s;
}

int main(void)
{
    Bitmap screen;
    void *mem;
    BYTE *beep;
    UWORD i, c, t = 0;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 1));
    beep = make_beep();
    if (!mem || !beep) { sys_exit(); return 20; }

    bm_init(&screen, mem, 320, 256, 1);
    for (i = 0; i < 150; i++)                       /* starfield */
        bm_plot(&screen, (WORD)(sys_rand() % 320), (WORD)(sys_rand() % 256), 1);
    for (i = 0; i < 64; i++)                        /* small triangle wave */
        wobble[i] = (BYTE)((i < 32 ? i : 63 - i) / 4 - 4);

    display_init(&screen, 0);
    pal_set(0, palette, 2);
    for (c = 0; c < 4; c++)                         /* all 4 sprite pairs */
        pal_set((UWORD)(17 + c * 4), spr_colours, 3);

    make_images();
    spr_mux_init(0, 8);
    for (i = 0; i < NBALLS; i++) {
        vspr_init(&balls[i], ball_img, 16);
        balls[i].x = (WORD)((i % PER_LANE) * 52 + (i / PER_LANE) * 13);
        spr_mux_add(&balls[i]);
    }
    vspr_init(&ship, ship_img, 16);
    ship.x = 152; ship.y = 230;
    spr_mux_add(&ship);
    display_on();

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1);

        t++;

        if ((j & JOY_LEFT) && ship.x > 0)      ship.x -= 2;
        if ((j & JOY_RIGHT) && ship.x < 304)   ship.x += 2;
        if ((j & JOY_UP) && ship.y > 0)        ship.y -= 2;
        if ((j & JOY_DOWN) && ship.y < 240)    ship.y += 2;

        for (i = 0; i < NBALLS; i++) {
            VSprite *b = &balls[i];
            UWORD lane = (UWORD)(i / PER_LANE);
            b->x = (WORD)(b->x + ((lane & 1) ? -1 : 1));
            if (b->x > 320) b->x = -16;
            if (b->x < -16) b->x = 320;
            b->y = (WORD)(24 + lane * 60 + wobble[(t + i * 8) & 63]);

            if (hidden[i]) {
                if (--hidden[i] == 0) b->visible = 1;
            } else if (vspr_collide(&ship, b)) {
                b->visible = 0;
                hidden[i] = 100;
                REGW(COLOR00) = 0x620;
                sfx_play(0, beep, 256, AUDIO_PERIOD(11000), 48);
            }
        }
        if ((t & 7) == 0) REGW(COLOR00) = 0x000;

        spr_mux_update();               /* visible from the next frame */
        sys_wait_vbl();
    }

    sys_exit();
    return 0;
}
