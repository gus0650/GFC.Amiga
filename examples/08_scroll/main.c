/* 08_scroll - a 200-column level (12.5 screens) scrolling horizontally,
   double buffered, with a platformer player (vsprite) and walking bobs.
   Joystick: run and jump.  ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define MAP_W 200
#define MAP_H 16
#define DEPTH 4
#define NTILES 6
#define SOLID 2
#define NBOBS 4
#define BOB_W 16
#define BOB_H 16

enum { T_SKY, T_STAR, T_GRASS, T_DIRT, T_BRICK, T_BLOCK };

static const UWORD palette[16] = {
    0x124, 0xfff, 0x3b3, 0x172, 0x853, 0x531, 0xb53, 0x977,
    0x99b, 0xddf, 0x557, 0xe33, 0xfa4, 0x000, 0x000, 0x000
};
static const UWORD player_colours[3] = { 0xfc9, 0xd22, 0x22d };

static UBYTE map[MAP_W * MAP_H];
static UWORD player_img[16 * 2];

typedef struct { WORD x, y, dx; WORD oldx[2], oldy[2]; } Walker;

static void tile_px(Bitmap *ts, UWORD n, UWORD x, UWORD y, UWORD c)
{
    UWORD p;
    for (p = 0; p < ts->depth; p++)
        if (c & (1 << p))
            bm_row(ts, (UWORD)(n * 16 + y), p)[x >> 3] |= (UBYTE)(0x80 >> (x & 7));
}

static void make_tiles(Bitmap *ts)
{
    UWORD x, y;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            tile_px(ts, T_STAR, x, y, (x == 7 && y == 6) ? 1 : 0);
            tile_px(ts, T_GRASS, x, y, y < 4 ? ((x + y) & 3 ? 2 : 3) : ((x * 7 + y * 3) % 5 ? 4 : 5));
            tile_px(ts, T_DIRT, x, y, (x * 7 + y * 3) % 5 ? 4 : 5);
            tile_px(ts, T_BRICK, x, y, (y % 8 == 7 || ((y / 8) & 1 ? x == 3 : x == 11)) ? 7 : 6);
            tile_px(ts, T_BLOCK, x, y, (x == 0 || y == 0) ? 9 : (x == 15 || y == 15) ? 10 : 8);
        }
}

static void make_map(void)
{
    UWORD x, y;
    for (y = 0; y < MAP_H; y++)
        for (x = 0; x < MAP_W; x++)
            map[y * MAP_W + x] = (UBYTE)((sys_rand() & 15) == 0 && y < 10 ? T_STAR : T_SKY);
    for (x = 0; x < MAP_W; x++) {
        BOOL pit = x > 8 && x < MAP_W - 4 && (x % 23 == 11 || x % 23 == 12);
        map[14 * MAP_W + x] = (UBYTE)(pit ? T_SKY : T_GRASS);
        map[15 * MAP_W + x] = (UBYTE)(pit ? T_SKY : T_DIRT);
        if (x % 17 == 5)                                  /* platforms */
            for (y = 0; y < 5 && x + y < MAP_W; y++)
                map[(9 + (x / 17) % 3) * MAP_W + x + y] = T_BRICK;
        if (x % 29 == 20) map[13 * MAP_W + x] = T_BLOCK;  /* steps */
    }
    for (y = 0; y < 14; y++) map[y * MAP_W + MAP_W - 1] = T_BLOCK;   /* end wall */
}

static void make_player(void)
{
    static const char *art[16] = {
        "     1111       ", "    111111      ", "    1 11 1      ", "    111111      ",
        "     1111       ", "   22222222     ", "  2 222222 2    ", "  2 222222 2    ",
        "    222222      ", "    333333      ", "    33  33      ", "    33  33      ",
        "    33  33      ", "    33  33      ", "   333  333     ", "                "
    };
    UWORD x, y;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            UWORD c = (UWORD)(art[y][x] == ' ' ? 0 : art[y][x] - '0');
            if (c & 1) player_img[y * 2] |= (UWORD)(0x8000 >> x);
            if (c & 2) player_img[y * 2 + 1] |= (UWORD)(0x8000 >> x);
        }
}

static BOOL make_bob(Bob *bob)            /* red blob with orange eye, colours 11/12 */
{
    ULONG words = (BOB_W / 16) * BOB_H * DEPTH;
    UWORD *img = (UWORD *)sys_alloc_chip(words * 2), *mask = (UWORD *)sys_alloc_chip(words * 2);
    UWORD x, y, p;
    if (!img || !mask) return 0;
    for (y = 0; y < BOB_H; y++)
        for (x = 0; x < BOB_W; x++) {
            WORD dx = (WORD)(x - 7), dy = (WORD)(y - 9);
            UWORD c = (dx * dx + dy * dy < 48 && y > 2) ? 11 : 0;
            if (c && x >= 8 && x <= 10 && y >= 6 && y <= 8) c = 12;
            for (p = 0; p < DEPTH; p++)
                if (c & (1 << p)) img[(y * DEPTH + p)] |= (UWORD)(0x8000 >> x);
        }
    bob_make_mask(img, mask, BOB_W, BOB_H, DEPTH);
    bob->img = img; bob->mask = mask; bob->w = BOB_W; bob->h = BOB_H; bob->depth = DEPTH;
    return 1;
}

int main(void)
{
    Bitmap buf[2], tiles;
    Bitmap *bufs[2];
    Tilemap tm;
    Scroller sc;
    VSprite player;
    Bob bob;
    Walker w[NBOBS];
    WORD px = 40, py = 100, vy = 0;
    BOOL on_ground = 0, fire_was = 0;
    UWORD i, cur = 0;
    void *m0, *m1, *mt;

    if (!sys_init()) return 20;
    m0 = sys_alloc_chip(BM_BYTES(SCROLL_BM_WIDTH, 256, DEPTH));
    m1 = sys_alloc_chip(BM_BYTES(SCROLL_BM_WIDTH, 256, DEPTH));
    mt = sys_alloc_chip(BM_BYTES(16, 16 * NTILES, DEPTH));
    if (!m0 || !m1 || !mt || !make_bob(&bob)) { sys_exit(); return 20; }
    bm_init(&buf[0], m0, SCROLL_BM_WIDTH, 256, DEPTH);
    bm_init(&buf[1], m1, SCROLL_BM_WIDTH, 256, DEPTH);
    bm_init(&tiles, mt, 16, 16 * NTILES, DEPTH);
    bufs[0] = &buf[0]; bufs[1] = &buf[1];
    make_tiles(&tiles);
    make_map();
    make_player();

    display_init(&buf[0], DISPLAY_HSCROLL);
    pal_set(0, palette, 16);
    pal_set(17, player_colours, 3);
    display_on();

    tilemap_init(&tm, &tiles, map, MAP_W, MAP_H);
    scroll_init(&sc, &tm, bufs, 2);

    spr_mux_init(0, 7);
    vspr_init(&player, player_img, 16);
    spr_mux_add(&player);

    for (i = 0; i < NBOBS; i++) {           /* walkers on the ground, ahead of the player */
        w[i].x = (WORD)(200 + i * 300); w[i].y = 14 * 16 - BOB_H; w[i].dx = (WORD)((i & 1) ? -1 : 1);
        w[i].oldx[0] = w[i].oldx[1] = -1;
    }

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1);
        WORD dx = 0, step;
        BOOL fire = (j & JOY_FIRE) != 0;

        /* --- player, as in 03_tilemap --- */
        if (j & JOY_LEFT)  dx = -2;
        if (j & JOY_RIGHT) dx = 2;
        if (dx && px + dx >= 0 && px + dx <= MAP_W * 16 - 16 &&
            !tilemap_rect_solid(&tm, (WORD)(px + dx + 2), py, 12, 16, SOLID))
            px = (WORD)(px + dx);
        if (fire && !fire_was && on_ground) vy = -84;
        fire_was = fire;
        if (vy < 96) vy += 5;
        on_ground = 0;
        for (step = (WORD)(vy >> 4); step; ) {
            WORD s = step > 0 ? 1 : -1;
            if (tilemap_rect_solid(&tm, (WORD)(px + 2), (WORD)(py + s), 12, 16, SOLID)) {
                if (s > 0) on_ground = 1;
                vy = 0;
                break;
            }
            py = (WORD)(py + s);
            step = (WORD)(step - s);
        }
        if (py > 256) { px = (WORD)(px > 64 ? px - 64 : 40); py = 40; vy = 0; }

        /* --- back buffer: erase bobs, scroll, draw bobs --- */
        for (i = 0; i < NBOBS; i++)
            if (w[i].oldx[cur] >= 0)
                scroll_redraw_rect(&sc, cur, w[i].oldx[cur], w[i].oldy[cur], BOB_W + 16, BOB_H);
        scroll_set(&sc, (WORD)(px - 152));
        scroll_update(&sc, cur);

        for (i = 0; i < NBOBS; i++) {
            WORD sx;
            if (tilemap_rect_solid(&tm, (WORD)(w[i].x + w[i].dx), w[i].y, BOB_W, BOB_H, SOLID) ||
                !tilemap_rect_solid(&tm, (WORD)(w[i].x + w[i].dx), (WORD)(w[i].y + BOB_H), BOB_W, 1, SOLID))
                w[i].dx = (WORD)-w[i].dx;          /* turn at walls and edges */
            else
                w[i].x = (WORD)(w[i].x + w[i].dx);
            w[i].oldx[cur] = -1;
            sx = (WORD)(w[i].x - (WORD)sc.camx);
            if (sx > -BOB_W && sx < SCREEN_W) {
                WORD bx = scroll_bm_x(&sc, w[i].x);
                if (bx >= 0) {
                    blit_bob(&buf[cur], &bob, bx, w[i].y);
                    w[i].oldx[cur] = (WORD)(w[i].x & ~15);
                    w[i].oldy[cur] = w[i].y;
                }
            }
        }
        blit_wait();

        player.x = (WORD)(px - (WORD)sc.camx);
        player.y = py;
        scroll_show(&sc, cur);
        spr_mux_update();
        sys_wait_vbl();
        cur ^= 1;
    }

    sys_exit();
    return 0;
}
