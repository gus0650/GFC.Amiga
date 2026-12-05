/* 03_tilemap - a two-screen-wide tile map with smooth horizontal
   scrolling and a little platformer player (a vsprite) that collides
   with the tiles. Joystick left/right: run, fire: jump.
   ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define MAP_W 40
#define MAP_H 16
#define WORLD_W (MAP_W * TILE_SIZE)          /* 640 */
#define NTILES 6
#define SOLID 2                              /* tiles >= 2 are solid */

enum { T_SKY, T_STAR, T_GRASS, T_DIRT, T_BRICK, T_BLOCK };

static const UWORD palette[16] = {
    0x124, 0xfff, 0x3b3, 0x172, 0x853, 0x531, 0xb53, 0x977,
    0x99b, 0xddf, 0x557, 0x000, 0x000, 0x000, 0x000, 0x000
};
static const UWORD player_colours[3] = { 0xfc9, 0xd22, 0x22d };

static UBYTE map[MAP_W * MAP_H];
static UWORD player_img[16 * 2];

static void tile_px(Bitmap *ts, UWORD n, UWORD x, UWORD y, UWORD c)
{
    UWORD p;
    for (p = 0; p < ts->depth; p++) {
        UBYTE *b = bm_row(ts, (UWORD)(n * 16 + y), p) + (x >> 3);
        if (c & (1 << p)) *b |= (UBYTE)(0x80 >> (x & 7));
    }
}

static void make_tiles(Bitmap *ts)
{
    UWORD x, y;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            /* T_SKY stays colour 0 */
            tile_px(ts, T_STAR, x, y, (x == 7 && y == 6) ? 1 : 0);
            tile_px(ts, T_GRASS, x, y, y < 4 ? ((x + y) & 3 ? 2 : 3) : ((x * 7 + y * 3) % 5 ? 4 : 5));
            tile_px(ts, T_DIRT, x, y, (x * 7 + y * 3) % 5 ? 4 : 5);
            tile_px(ts, T_BRICK, x, y,
                    (y % 8 == 7 || ((y / 8) & 1 ? x == 3 : x == 11)) ? 7 : 6);
            tile_px(ts, T_BLOCK, x, y,
                    (x == 0 || y == 0) ? 9 : (x == 15 || y == 15) ? 10 : 8);
        }
}

static void make_map(void)
{
    UWORD x, y;
    for (y = 0; y < MAP_H; y++)
        for (x = 0; x < MAP_W; x++) {
            UBYTE t = (sys_rand() & 15) == 0 && y < 10 ? T_STAR : T_SKY;
            if (y == 14) t = T_GRASS;
            if (y == 15) t = T_DIRT;
            if (y >= 14 && (x == 12 || x == 13 || x == 27 || x == 28)) t = T_SKY;   /* pits */
            map[y * MAP_W + x] = t;
        }
    for (x = 5; x < 10; x++)   map[10 * MAP_W + x] = T_BRICK;
    for (x = 15; x < 19; x++)  map[7 * MAP_W + x]  = T_BRICK;
    for (x = 30; x < 36; x++)  map[9 * MAP_W + x]  = T_BRICK;
    for (y = 12; y < 14; y++)  map[y * MAP_W + 22] = T_BLOCK;   /* jumpable */
    for (y = 12; y < 14; y++)  map[y * MAP_W + 37] = T_BLOCK;
    map[0 * MAP_W + 0] = T_SKY;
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
            UWORD bit = (UWORD)(0x8000 >> x);
            if (c & 1) player_img[y * 2] |= bit;
            if (c & 2) player_img[y * 2 + 1] |= bit;
        }
}

int main(void)
{
    Bitmap world, tiles;
    Tilemap tm;
    VSprite player;
    void *wmem, *tmem;
    WORD px = 40, py = 100, vy = 0, cam = 0;
    BOOL on_ground = 0, fire_was = 0;

    if (!sys_init()) return 20;
    wmem = sys_alloc_chip(BM_BYTES(WORLD_W, 256, 4));
    tmem = sys_alloc_chip(BM_BYTES(16, 16 * NTILES, 4));
    if (!wmem || !tmem) { sys_exit(); return 20; }

    bm_init(&world, wmem, WORLD_W, 256, 4);
    bm_init(&tiles, tmem, 16, 16 * NTILES, 4);
    make_tiles(&tiles);
    make_map();
    make_player();

    display_init(&world, DISPLAY_HSCROLL);
    pal_set(0, palette, 16);
    pal_set(17, player_colours, 3);
    display_on();

    tilemap_init(&tm, &tiles, map, MAP_W, MAP_H);
    tilemap_draw(&tm, &world, 0, 0, MAP_W, MAP_H);
    blit_wait();

    spr_mux_init(0, 7);                       /* sprite 7 is lost to HSCROLL */
    vspr_init(&player, player_img, 16);
    spr_mux_add(&player);

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1);
        WORD dx = 0, step;
        BOOL fire = (j & JOY_FIRE) != 0;

        /* horizontal: move if the 12x16 body doesn't hit a solid tile */
        if (j & JOY_LEFT)  dx = -2;
        if (j & JOY_RIGHT) dx = 2;
        if (dx && px + dx >= 0 && px + dx <= WORLD_W - 16 &&
            !tilemap_rect_solid(&tm, (WORD)(px + dx + 2), py, 12, 16, SOLID))
            px = (WORD)(px + dx);

        /* vertical: gravity in 1/16 pixels, then move pixel by pixel */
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
        if (py > 256) { px = 40; py = 100; vy = 0; }    /* fell into a pit */

        /* camera follows the player */
        cam = (WORD)(px - 152);
        if (cam < 0) cam = 0;
        if (cam > WORLD_W - 336) cam = WORLD_W - 336;
        player.x = (WORD)(px - cam);
        player.y = py;

        display_show(&world, (UWORD)cam, 0);   /* both take effect at the */
        spr_mux_update();                      /* next vertical blank     */
        sys_wait_vbl();
    }

    sys_exit();
    return 0;
}
