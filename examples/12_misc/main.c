/* 12_misc - tests the functions no other example uses.
   Top: automatic checks, each shown as OK or FAIL.
   Bottom: interactive checks.
   Joystick in port 2: move the ship. Fire (press and release): target
   vsprite on/off. Hold fire + up/down, or button 2 / button 3: tone volume.
   Keyboard: SPACE held? R: target on/off. A / Z: volume.
   ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define DEMO_VERSION "V0.3"

#define C_TEXT 1
#define C_DIM  2
#define C_OK   3
#define C_FAIL 4
#define C_BOX  6

static const UWORD palette[8] = { 0x000, 0xfff, 0x888, 0x2d2, 0xe22, 0xfd2, 0x24c, 0xf82 };
static const UWORD spr_colours[3] = { 0xfd2, 0xf82, 0xfff };

static UWORD ship_img[16 * 2], target_img[16 * 2];
static __chip UWORD hw_sprite[2 + 16 * 2 + 2];   /* channel 6, set by hand */
static __chip BYTE tone[32];
static UBYTE map[20 * 16];
static UBYTE scroll_map[40];

static void result(Bitmap *bm, UWORD y, const char *name, BOOL ok)
{
    text_draw(bm, 8, y, name, C_TEXT, 0);
    text_draw(bm, 160, y, ok ? "OK  " : "FAIL", ok ? C_OK : C_FAIL, 0);
}

static void make_images(void)
{
    UWORD y;
    for (y = 0; y < 16; y++) {
        UWORD w = (UWORD)(y < 8 ? y : 15 - y);               /* ship: a diamond */
        ship_img[y * 2] = (UWORD)(((1UL << (2 * w + 2)) - 1) << (7 - w));
        target_img[y * 2 + 1] = (UWORD)((y == 0 || y == 15) ? 0xffff : 0x8001);   /* a frame */
    }
}

static void make_hw_sprite(WORD x, WORD y)          /* control words + a solid 16x16 block */
{
    UWORD vstart = (UWORD)(y + 0x2c), vstop = (UWORD)(vstart + 16), hstart = (UWORD)(x + 128), i;
    hw_sprite[0] = (UWORD)(((vstart & 0xff) << 8) | ((hstart >> 1) & 0xff));
    hw_sprite[1] = (UWORD)(((vstop & 0xff) << 8) | ((vstart >> 6) & 4) | ((vstop >> 7) & 2) | (hstart & 1));
    for (i = 0; i < 16; i++) { hw_sprite[2 + i * 2] = 0xffff; hw_sprite[3 + i * 2] = 0x0000; }
    hw_sprite[34] = hw_sprite[35] = 0;
}

static void big_glyph(Bitmap *bm, WORD x0, WORD y0, char c)
{
    const UBYTE *g = text_glyph(c);
    WORD r, b, dx, dy;
    for (r = 0; r < 8; r++)
        for (b = 0; b < 8; b++)
            if (g[r] & (0x80 >> b))
                for (dy = 0; dy < 4; dy++)
                    for (dx = 0; dx < 4; dx++)
                        bm_plot(bm, (WORD)(x0 + b * 4 + dx), (WORD)(y0 + r * 4 + dy), C_BOX);
}

int main(void)
{
    Bitmap screen, sbm, stiles;
    Bitmap *sbufs[1];
    Tilemap tm, stm;
    Scroller sc;
    VSprite ship, target;
    VSprite *list[1];
    Rect zone, ra, rb;
    UWORD pal[32], npal = 0, i, vol = 32;
    UBYTE save[100];
    BOOL size_ok, pal_ok, srand_ok, alloc_ok, reset_ok, clear_ok, rect_ok;
    BOOL target_on = 1, fire_was = 0, fire_used = 0;
    UWORD vol_delay = 0;
    void *mem;

    /* --- checks that need the OS: before sys_init --- */
    for (i = 0; i < 100; i++) save[i] = (UBYTE)i;
    size_ok = file_save("PROGDIR:size.tmp", save, 100) && file_size("PROGDIR:size.tmp") == 100
              && file_size("PROGDIR:does-not-exist") == -1;
    pal_ok = iff_load_palette(DATA_PATH("pal.iff"), pal, &npal) && npal == 16;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 4));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 4);
    display_init(&screen, 0);
    pal_set(0, palette, 8);
    if (pal_ok) pal_set(8, pal + 8, 8);            /* colours 8-15 from pal.iff */
    pal_set(17, spr_colours, 3);
    pal_set(25, spr_colours, 3);
    pal_set(29, spr_colours, 3);
    display_on();

    /* --- automatic checks --- */
    {   /* sys_srand: the same seed gives the same numbers */
        UWORD a[4], b[4];
        sys_srand(1234); for (i = 0; i < 4; i++) a[i] = sys_rand();
        sys_srand(1234); for (i = 0; i < 4; i++) b[i] = sys_rand();
        srand_ok = a[0] == b[0] && a[3] == b[3] && a[0] != a[1];
    }
    {   /* sys_alloc in any RAM: write, read back, free */
        UBYTE *p = (UBYTE *)sys_alloc(4096, MEM_ANY);
        alloc_ok = p != NULL;
        if (p) {
            for (i = 0; i < 4096; i++) p[i] = (UBYTE)(i * 7);
            for (i = 0; i < 4096; i++) if (p[i] != (UBYTE)(i * 7)) alloc_ok = 0;
            sys_free(p);
        }
    }
    {   /* rect_overlap / rect_contains */
        ra.x = 10; ra.y = 10; ra.w = 20; ra.h = 20;
        rb.x = 25; rb.y = 25; rb.w = 10; rb.h = 10;
        rect_ok = rect_overlap(&ra, &rb) && rect_contains(&ra, 10, 29) && !rect_contains(&ra, 30, 10);
        rb.x = 30;
        rect_ok = rect_ok && !rect_overlap(&ra, &rb);
    }
    {   /* blit_clear: fill a box, clear a hole in it, check the hole is 0 */
        UWORD y, x, p;
        for (y = 120; y < 152; y++) for (x = 28; x < 32; x++) bm_row(&screen, y, 1)[x] = 0xff;
        blit_clear(&screen, 240, 128, 16, 16);
        blit_wait();
        clear_ok = 1;
        for (y = 128; y < 144; y++) for (p = 0; p < 4; p++)
            if (bm_row(&screen, y, p)[30] || bm_row(&screen, y, p)[31]) clear_ok = 0;
        if (bm_row(&screen, 120, 1)[30] != 0xff) clear_ok = 0;    /* outside stays */
    }
    {   /* scroll_reset: after a reset the scroller holds no columns */
        void *sm = sys_alloc_chip(BM_BYTES(SCROLL_BM_WIDTH, 16, 1));
        void *tmem = sys_alloc_chip(BM_BYTES(16, 16, 1));
        reset_ok = 0;
        if (sm && tmem) {
            bm_init(&sbm, sm, SCROLL_BM_WIDTH, 16, 1);
            bm_init(&stiles, tmem, 16, 16, 1);
            tilemap_init(&stm, &stiles, scroll_map, 40, 1);
            sbufs[0] = &sbm;
            scroll_init(&sc, &stm, sbufs, 1);
            scroll_update(&sc, 0);
            reset_ok = sc.lo[0] <= sc.hi[0];
            scroll_reset(&sc);
            reset_ok = reset_ok && sc.lo[0] > sc.hi[0];
            scroll_update(&sc, 0);
            reset_ok = reset_ok && sc.lo[0] == 0 && sc.hi[0] == 19;
            blit_wait();
        }
    }

    text_draw(&screen, 8, 0, "GFC.AMIGA 12_MISC " DEMO_VERSION, C_OK, 0);
    result(&screen, 12, "FILE_SIZE", size_ok);
    result(&screen, 22, "IFF_LOAD_PALETTE", pal_ok);
    result(&screen, 32, "SYS_SRAND", srand_ok);
    result(&screen, 42, "SYS_ALLOC MEM_ANY", alloc_ok);
    result(&screen, 52, "RECT_OVERLAP/CONT", rect_ok);
    result(&screen, 62, "BLIT_CLEAR", clear_ok);
    result(&screen, 72, "SCROLL_RESET", reset_ok);
    text_draw(&screen, 8, 82, "SYS_FRAME_RATE", C_TEXT, 0);
    text_number(&screen, 160, 82, sys_frame_rate(), 2, C_OK, 0);
    text_draw(&screen, 184, 82, "HZ", C_OK, 0);
    text_draw(&screen, 8, 92, "PALETTE FROM PAL.IFF:", C_DIM, 0);
    for (i = 0; i < 8; i++) {                       /* bar in colours 8-15 */
        UWORD y, x;
        for (y = 102; y < 110; y++) for (x = 0; x < 2; x++) {
            UWORD p, c = (UWORD)(8 + i);
            for (p = 0; p < 4; p++) bm_row(&screen, y, p)[1 + i * 2 + x] = (UBYTE)((c & (1 << p)) ? 0xff : 0);
        }
    }
    text_draw(&screen, 232, 92, "TEXT_GLYPH", C_DIM, 0);
    big_glyph(&screen, 256, 24, 'G');
    text_draw(&screen, 208, 152, "CLEARED", C_DIM, 0);

    /* --- interactive part --- */
    zone.x = 120; zone.y = 180; zone.w = 48; zone.h = 32;   /* screen coordinates */
    {
        UWORD x, y;
        for (x = (UWORD)zone.x; x < (UWORD)(zone.x + zone.w); x++) {
            bm_plot(&screen, (WORD)x, zone.y, C_BOX); bm_plot(&screen, (WORD)x, (WORD)(zone.y + zone.h - 1), C_BOX);
        }
        for (y = (UWORD)zone.y; y < (UWORD)(zone.y + zone.h); y++) {
            bm_plot(&screen, zone.x, (WORD)y, C_BOX); bm_plot(&screen, (WORD)(zone.x + zone.w - 1), (WORD)y, C_BOX);
        }
    }
    text_draw(&screen, 120, 168, "ZONE", C_DIM, 0);

    for (i = 0; i < 20 * 16; i++) map[i] = (UBYTE)((i % 20) / 5);   /* 4 vertical stripes, tiles 0-3 */
    tilemap_init(&tm, NULL, map, 20, 16);

    make_images();
    spr_mux_init(0, 6);                             /* channels 6 and 7: by hand */
    vspr_init(&ship, ship_img, 16);   ship.x = 40;    ship.y = 190;
    vspr_init(&target, target_img, 16); target.x = 72; target.y = 190;
    spr_mux_add(&ship);
    spr_mux_add(&target);
    list[0] = &target;
    make_hw_sprite(220, 190);
    display_set_sprite_ptr(6, hw_sprite);
    coll_hw_setup(0x1000);                          /* ENSP1: sprites 0+1 count as group 0 */
    for (i = 0; i < 32; i++) tone[i] = (BYTE)(i < 16 ? 50 : -50);
    sfx_loop(0, tone, 16, 300, (UBYTE)vol);

    text_draw(&screen, 8, 224, "FIRE:TARGET  FIRE+U/D,B2/B3:VOL", C_DIM, 0);

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1), clx;
        WORD hit;
        if (j & JOY_LEFT  && ship.x > 0)   ship.x -= 2;
        if (j & JOY_RIGHT && ship.x < 304) ship.x += 2;
        if (j & JOY_FIRE) {                         /* fire held: up/down = volume */
            if (vol_delay) vol_delay--;
            else if (j & JOY_UP && vol < 64)  { vol = (UWORD)(vol + 8); sfx_volume(0, (UBYTE)vol); vol_delay = 10; fire_used = 1; }
            else if (j & JOY_DOWN && vol > 0) { vol = (UWORD)(vol - 8); sfx_volume(0, (UBYTE)vol); vol_delay = 10; fire_used = 1; }
        } else if (j & (JOY_FIRE2 | JOY_FIRE3)) {   /* button 2 = louder, button 3 = quieter */
            if (vol_delay) vol_delay--;
            else if (j & JOY_FIRE2 && vol < 64) { vol = (UWORD)(vol + 8); sfx_volume(0, (UBYTE)vol); vol_delay = 10; }
            else if (j & JOY_FIRE3 && vol > 0)  { vol = (UWORD)(vol - 8); sfx_volume(0, (UBYTE)vol); vol_delay = 10; }
        } else {
            if (j & JOY_UP    && ship.y > 160) ship.y -= 2;
            if (j & JOY_DOWN  && ship.y < 206) ship.y += 2;
            vol_delay = 0;
        }
        if ((fire_was && !(j & JOY_FIRE) && !fire_used) || key_hit(0x13)) {   /* fire released, or R */
            if (target_on) spr_mux_remove(&target); else spr_mux_add(&target);
            target_on = (BOOL)!target_on;
        }
        if (!(j & JOY_FIRE)) fire_used = 0;
        fire_was = (BOOL)((j & JOY_FIRE) != 0);
        if (key_hit(KEY_A) && vol < 64) { vol = (UWORD)(vol + 8); sfx_volume(0, (UBYTE)vol); }
        if (key_hit(KEY_Z) && vol > 0)  { vol = (UWORD)(vol - 8); sfx_volume(0, (UBYTE)vol); }

        hit = target_on ? vspr_collide_any(&ship, list, 1) : -1;
        clx = coll_hw_read();                       /* reading clears it */

        text_draw(&screen, 8, 236, "HIT", C_TEXT, 0);
        text_draw(&screen, 40, 236, hit >= 0 ? "TARGET" : "-     ", hit >= 0 ? C_OK : C_DIM, 0);
        text_draw(&screen, 104, 236, "ZONE", C_TEXT, 0);
        text_draw(&screen, 144, 236, vspr_rect(&ship, &zone) ? "YES" : "-  ", C_OK, 0);
        text_draw(&screen, 176, 236, "HW", C_TEXT, 0);
        text_draw(&screen, 200, 236, (clx & CLX_SPR0_SPR6) ? "YES" : "-  ", C_OK, 0);
        text_draw(&screen, 232, 236, "TILE", C_TEXT, 0);
        text_number(&screen, 272, 236, tilemap_at_pixel(&tm, (WORD)(ship.x + 8), (WORD)(ship.y + 8)), 1, C_OK, 0);
        text_draw(&screen, 8, 246, "SPACE", C_TEXT, 0);
        text_draw(&screen, 56, 246, key_down(KEY_SPACE) ? "HELD" : "-   ", C_OK, 0);
        text_draw(&screen, 8, 214, "FIRE", C_TEXT, 0);
        text_draw(&screen, 48, 214, (j & JOY_FIRE) ? "HELD" : "-   ", C_OK, 0);
        text_draw(&screen, 104, 214, "B2", C_TEXT, 0);
        text_draw(&screen, 128, 214, (j & JOY_FIRE2) ? "HELD" : "-   ", C_OK, 0);
        text_draw(&screen, 176, 214, "B3", C_TEXT, 0);
        text_draw(&screen, 200, 214, (j & JOY_FIRE3) ? "HELD" : "-   ", C_OK, 0);
        text_draw(&screen, 104, 246, "TARGET", C_TEXT, 0);
        text_draw(&screen, 160, 246, target_on ? "ON " : "OFF", C_OK, 0);
        text_draw(&screen, 200, 246, "VOL", C_TEXT, 0);
        text_number(&screen, 232, 246, vol, 2, C_OK, 0);

        spr_mux_update();
        sys_wait_vbl();
    }

    sfx_stop(0);
    sys_exit();
    return 0;
}
