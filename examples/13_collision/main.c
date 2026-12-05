/* 13_collision - every collision test in one picture.
   - HIT:  vspr_collide_any, ship against the orange target vsprite
   - ZONE: vspr_rect, ship against a rectangle (the blue box)
   - HW:   coll_hw_read, the hardware's own pixel collision between the
           ship (sprite 0) and a sprite set up by hand in channel 6
           (display_set_sprite_ptr)
   - TILE: tilemap_at_pixel, the map tile under the ship (4 stripes)
   Joystick in port 2: move. Fire: target on/off (spr_mux_remove/add).
   Keyboard: cursor keys, SPACE. ESC: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"

#define C_TEXT 1
#define C_DIM  2
#define C_OK   3
#define C_BOX  6

static const UWORD palette[8]  = { 0x000, 0xfff, 0x888, 0x2d2, 0x123, 0x234, 0x24c, 0x345 };
static const UWORD spr_colours[3] = { 0xfd2, 0xf82, 0xfff };

static UWORD ship_img[16 * 2], target_img[16 * 2];
static __chip UWORD hw_sprite[2 + 16 * 2 + 2];
static UBYTE map[20 * 16];

static void box(Bitmap *bm, UWORD x, UWORD y, UWORD w, UWORD h, UBYTE c)
{
    UWORD r, b, p;
    for (r = y; r < y + h; r++)
        for (p = 0; p < bm->depth; p++) {
            UBYTE *row = bm_row(bm, r, p) + x / 8;
            for (b = 0; b < w / 8; b++) row[b] = (UBYTE)((c & (1 << p)) ? 0xff : 0);
        }
}

static void make_images(void)
{
    UWORD y;
    for (y = 0; y < 16; y++) {
        UWORD w = (UWORD)(y < 8 ? y : 15 - y);                 /* ship: a diamond */
        ship_img[y * 2] = (UWORD)(((1UL << (2 * w + 2)) - 1) << (7 - w));
        target_img[y * 2 + 1] = (UWORD)((y == 0 || y == 15) ? 0xffff : 0x8001);   /* a frame */
    }
}

static void make_hw_sprite(WORD x, WORD y)    /* control words + a solid 16x16 block */
{
    UWORD vstart = (UWORD)(y + 0x2c), vstop = (UWORD)(vstart + 16), hstart = (UWORD)(x + 128), i;
    hw_sprite[0] = (UWORD)(((vstart & 0xff) << 8) | ((hstart >> 1) & 0xff));
    hw_sprite[1] = (UWORD)(((vstop & 0xff) << 8) | ((vstart >> 6) & 4) | ((vstop >> 7) & 2) | (hstart & 1));
    for (i = 0; i < 16; i++) { hw_sprite[2 + i * 2] = 0xffff; hw_sprite[3 + i * 2] = 0; }
    hw_sprite[34] = hw_sprite[35] = 0;
}

int main(void)
{
    Bitmap screen;
    Tilemap tm;
    VSprite ship, target;
    VSprite *list[1];
    Rect zone;
    UWORD i, prev = 0;
    BOOL target_on = 1;
    void *mem;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 3));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 3);
    display_init(&screen, 0);
    pal_set(0, palette, 8);
    pal_set(17, spr_colours, 3);
    pal_set(29, spr_colours, 3);
    display_on();

    /* the map: 4 vertical stripes of 5 tiles (80 px), tile numbers 0-3,
       drawn as 4 shades so you can see which one the ship is on */
    for (i = 0; i < 20 * 16; i++) map[i] = (UBYTE)((i % 20) / 5);
    tilemap_init(&tm, NULL, map, 20, 16);
    for (i = 0; i < 4; i++) {
        box(&screen, (UWORD)(i * 80), 40, 80, 136, (UBYTE)(i == 0 ? 0 : i == 1 ? 4 : i == 2 ? 5 : 7));
        text_number(&screen, (UWORD)(i * 80 + 36), 44, i, 1, C_DIM, TEXT_TRANSPARENT);
    }
    zone.x = 120; zone.y = 112; zone.w = 48; zone.h = 40;
    for (i = 0; i < 48; i++) { bm_plot(&screen, (WORD)(120 + i), 112, C_BOX); bm_plot(&screen, (WORD)(120 + i), 151, C_BOX); }
    for (i = 0; i < 40; i++) { bm_plot(&screen, 120, (WORD)(112 + i), C_BOX); bm_plot(&screen, 167, (WORD)(112 + i), C_BOX); }
    text_draw(&screen, 128, 100, "ZONE", C_TEXT, TEXT_TRANSPARENT);

    text_draw(&screen, 8, 0, "GFC.AMIGA COLLISION " VERSION, C_OK, 0);
    text_draw(&screen, 8, 12, "JOY: MOVE  FIRE: TARGET ON/OFF", C_DIM, 0);
    text_draw(&screen, 8, 236, "ESC OR HOLD B2 (2 S): QUIT", C_DIM, 0);

    make_images();
    spr_mux_init(0, 6);                       /* channels 6 and 7 stay free for the hand-made sprite */
    vspr_init(&ship, ship_img, 16);     ship.x = 24;  ship.y = 120;
    vspr_init(&target, target_img, 16); target.x = 64; target.y = 120;
    spr_mux_add(&ship);
    spr_mux_add(&target);
    list[0] = &target;
    make_hw_sprite(260, 120);
    display_set_sprite_ptr(6, hw_sprite);
    coll_hw_setup(0x1000);                    /* ENSP1: sprite 1 counts with sprite 0 */

    while (!key_hit(KEY_ESC) && !joy_quit()) {
        UWORD j = joy_read(1), clx;
        WORD hit;
        if (key_down(KEY_LEFT))  j |= JOY_LEFT;
        if (key_down(KEY_RIGHT)) j |= JOY_RIGHT;
        if (key_down(KEY_UP))    j |= JOY_UP;
        if (key_down(KEY_DOWN))  j |= JOY_DOWN;
        if (key_down(KEY_SPACE)) j |= JOY_FIRE;
        if (j & JOY_LEFT  && ship.x > 0)   ship.x -= 2;
        if (j & JOY_RIGHT && ship.x < 304) ship.x += 2;
        if (j & JOY_UP    && ship.y > 40)  ship.y -= 2;
        if (j & JOY_DOWN  && ship.y < 160) ship.y += 2;
        if (j & JOY_FIRE & ~prev) {
            if (target_on) spr_mux_remove(&target); else spr_mux_add(&target);
            target_on = (BOOL)!target_on;
        }
        prev = j;

        hit = target_on ? vspr_collide_any(&ship, list, 1) : -1;
        clx = coll_hw_read();                 /* reading clears it */

        text_draw(&screen, 8, 188, "HIT", C_TEXT, 0);
        text_draw(&screen, 48, 188, hit >= 0 ? "YES" : "-  ", C_OK, 0);
        text_draw(&screen, 96, 188, "ZONE", C_TEXT, 0);
        text_draw(&screen, 136, 188, vspr_rect(&ship, &zone) ? "YES" : "-  ", C_OK, 0);
        text_draw(&screen, 184, 188, "HW", C_TEXT, 0);
        text_draw(&screen, 208, 188, (clx & CLX_SPR0_SPR6) ? "YES" : "-  ", C_OK, 0);
        text_draw(&screen, 8, 204, "TILE", C_TEXT, 0);
        text_number(&screen, 48, 204, tilemap_at_pixel(&tm, (WORD)(ship.x + 8), (WORD)(ship.y + 8)), 1, C_OK, 0);
        text_draw(&screen, 96, 204, "TARGET", C_TEXT, 0);
        text_draw(&screen, 152, 204, target_on ? "ON " : "OFF", C_OK, 0);

        spr_mux_update();
        sys_wait_vbl();
    }
    sys_exit();
    return 0;
}
