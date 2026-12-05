/* 10_dualpf - dual playfield parallax. Back playfield: mountains, scrolling
   at a quarter of the speed. Front playfield: ground and platforms. Each
   playfield is 3 planes (8 colours), has its own bitmap, its own map and
   its own scroller. Colour 0 of the front is transparent, so the back shows
   through; colour 0 of the back shows COLOR00 (the sky).
   Joystick left/right: scroll.  ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define MAP_W 120
#define MAP_H 16
#define DEPTH 3

/* front: colours 0-7 (0 = transparent); back: colours 8-15 (8 = transparent) */
static const UWORD palette[16] = {
    0x58b, 0x3b3, 0x172, 0x853, 0x531, 0xb53, 0x977, 0xfe8,   /* front, 0 = sky */
    0x000, 0x667, 0x889, 0xaab, 0xeef, 0x445, 0x334, 0x223    /* back */
};

static UBYTE front_map[MAP_W * MAP_H], back_map[MAP_W * MAP_H];

static void px(Bitmap *ts, UWORD n, UWORD x, UWORD y, UWORD c)
{
    UWORD p;
    for (p = 0; p < ts->depth; p++)
        if (c & (1 << p))
            bm_row(ts, (UWORD)(n * 16 + y), p)[x >> 3] |= (UBYTE)(0x80 >> (x & 7));
}

static void make_tiles(Bitmap *front, Bitmap *back)
{
    UWORD x, y;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            /* front: 0 empty, 1 grass, 2 dirt, 3 brick */
            px(front, 1, x, y, y < 4 ? ((x + y) & 3 ? 1 : 2) : ((x * 7 + y * 3) % 5 ? 3 : 4));
            px(front, 2, x, y, (x * 7 + y * 3) % 5 ? 3 : 4);
            px(front, 3, x, y, (y % 8 == 7 || ((y / 8) & 1 ? x == 3 : x == 11)) ? 6 : 5);
            /* back: 0 empty, 1 slope up, 2 slope down, 3 rock, 4 snow peak */
            px(back, 1, x, y, y >= 15 - x ? (x > 10 ? 2 : 1) : 0);
            px(back, 2, x, y, y >= x ? (x < 5 ? 2 : 1) : 0);
            px(back, 3, x, y, ((x + y * 3) % 7) ? 1 : 5);
            px(back, 4, x, y, (y >= 15 - x && y >= x - 0) ? (y < 6 ? 4 : 3) : 0);
        }
}

static void make_maps(void)
{
    UWORD x, y, h;
    for (x = 0; x < MAP_W; x++) {
        /* front: ground with gaps and platforms */
        BOOL gap = (x % 19 == 9 || x % 19 == 10);
        front_map[14 * MAP_W + x] = (UBYTE)(gap ? 0 : 1);
        front_map[15 * MAP_W + x] = (UBYTE)(gap ? 0 : 2);
        if (x % 13 < 4) front_map[(8 + x % 3) * MAP_W + x] = 3;
        /* back: a mountain range, heights 3-8 tiles */
        h = (UWORD)(3 + (x * 7 % 11) % 6);
        for (y = 0; y < MAP_H; y++) {
            UBYTE t = 0;
            if (y > MAP_H - h) t = 3;
            else if (y == MAP_H - h) t = (UBYTE)(h >= 7 ? 4 : ((x & 1) ? 1 : 2));
            back_map[y * MAP_W + x] = t;
        }
    }
}

int main(void)
{
    Bitmap fbm, bbm, ftiles, btiles;
    Bitmap *fb[1], *bb[1];
    Tilemap ftm, btm;
    Scroller fs, bs;
    void *m[4];
    UWORD i;
    WORD cam = 0;

    if (!sys_init()) return 20;
    m[0] = sys_alloc_chip(BM_BYTES(SCROLL_BM_WIDTH, 256, DEPTH));
    m[1] = sys_alloc_chip(BM_BYTES(SCROLL_BM_WIDTH, 256, DEPTH));
    m[2] = sys_alloc_chip(BM_BYTES(16, 16 * 4, DEPTH));
    m[3] = sys_alloc_chip(BM_BYTES(16, 16 * 5, DEPTH));
    for (i = 0; i < 4; i++) if (!m[i]) { sys_exit(); return 20; }
    bm_init(&fbm, m[0], SCROLL_BM_WIDTH, 256, DEPTH);
    bm_init(&bbm, m[1], SCROLL_BM_WIDTH, 256, DEPTH);
    bm_init(&ftiles, m[2], 16, 16 * 4, DEPTH);
    bm_init(&btiles, m[3], 16, 16 * 5, DEPTH);
    make_tiles(&ftiles, &btiles);
    make_maps();

    if (!display_init_dual(&fbm, &bbm, DISPLAY_HSCROLL)) { sys_exit(); return 20; }
    pal_set(0, palette, 16);
    display_on();

    tilemap_init(&ftm, &ftiles, front_map, MAP_W, MAP_H);
    tilemap_init(&btm, &btiles, back_map, MAP_W, MAP_H);
    fb[0] = &fbm; bb[0] = &bbm;
    scroll_init(&fs, &ftm, fb, 1);
    scroll_init(&bs, &btm, bb, 1);
    scroll_use_playfield(&fs, 1);
    scroll_use_playfield(&bs, 2);

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1);
        if (j & JOY_RIGHT) cam = (WORD)(cam + 4);
        if (j & JOY_LEFT)  cam = (WORD)(cam - 4);
        if (cam < 0) cam = 0;
        if (cam > (WORD)fs.maxx) cam = (WORD)fs.maxx;
        scroll_set(&fs, cam);
        scroll_set(&bs, (WORD)(cam / 4));
        scroll_update(&fs, 0);
        scroll_update(&bs, 0);
        blit_wait();
        scroll_show(&fs, 0);
        scroll_show(&bs, 0);
        sys_wait_vbl();
    }

    sys_exit();
    return 0;
}
