/* 06_files - loading and saving from disk.
   Loads an IFF tile sheet and a raw tile map from PROGDIR:data/, can load
   another level during the game, and saves/restores the player state.

   Joystick: run and jump. Coins: collect them.
   1 / 2: load level 1 / 2 from disk     S: save     L: load the save
   Background flashes green when a load/save worked, red when it failed.
   ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define MAP_W 40
#define MAP_H 16
#define WORLD_W (MAP_W * TILE_SIZE)
#define T_COIN 2
#define SOLID 3                 /* tiles >= 3 are solid */
#define SAVE_FILE "PROGDIR:save.dat"

typedef struct {                /* what S writes and L reads back */
    UBYTE magic[4];             /* "SAV1" */
    WORD  px, py;
    UWORD level, coins;
} SaveData;

static const UWORD player_colours[3] = { 0xfc9, 0xd22, 0x22d };
static UWORD player_img[16 * 2];
static UWORD palette[32];
static UWORD flash;

static Bitmap world, sheet, tiles;
static Tilemap tm;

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

static void feedback(BOOL ok)
{
    REGW(COLOR00) = ok ? 0x2a2 : 0xc22;
    flash = 12;
}

static BOOL load_level(UWORD n)
{
    UBYTE *old = tm.map;
    BOOL ok = tilemap_load(&tm, &tiles,
                           n == 1 ? DATA_PATH("level1.bin") : DATA_PATH("level2.bin"),
                           MAP_W, MAP_H);
    if (ok) {
        sys_free(old);
        tilemap_draw(&tm, &world, 0, 0, MAP_W, MAP_H);
        blit_wait();
    }
    return ok;
}

int main(void)
{
    VSprite player;
    UWORD ncol = 0, level = 1, coins = 0;
    WORD px = 40, py = 100, vy = 0, cam = 0;
    BOOL on_ground = 0, fire_was = 0;
    void *wmem;

    /* 1. load the picture while the OS still runs normally */
    if (!iff_load(DATA_PATH("tiles.iff"), &sheet, palette, &ncol))
        return 20;

    /* 2. take over, then the blitter can cut the sheet into a tile column */
    if (!sys_init()) return 20;
    wmem = sys_alloc_chip(BM_BYTES(WORLD_W, 256, sheet.depth));
    if (!wmem) { sys_exit(); return 20; }
    bm_init(&world, wmem, WORLD_W, 256, sheet.depth);
    display_init(&world, DISPLAY_HSCROLL);
    pal_set(0, palette, ncol);
    pal_set(17, player_colours, 3);
    display_on();
    if (!tiles_from_sheet(&tiles, &sheet, 0)) { sys_exit(); return 20; }

    /* 3. load the first map during the game (hands the OS back briefly) */
    tm.map = NULL;
    if (!load_level(1)) { sys_exit(); return 20; }

    make_player();
    spr_mux_init(0, 7);
    vspr_init(&player, player_img, 16);
    spr_mux_add(&player);

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        UWORD j = joy_read(1);
        WORD dx = 0, step;
        BOOL fire = (j & JOY_FIRE) != 0;

        /* --- disk actions --- */
        if (key_hit(0x01)) { feedback(load_level(1)); level = 1; px = 40; py = 100; }
        if (key_hit(0x02)) { feedback(load_level(2)); level = 2; px = 40; py = 100; }
        if (key_hit(0x21)) {                                   /* S */
            SaveData s;
            s.magic[0] = 'S'; s.magic[1] = 'A'; s.magic[2] = 'V'; s.magic[3] = '1';
            s.px = px; s.py = py; s.level = level; s.coins = coins;
            feedback(file_save(SAVE_FILE, &s, sizeof(s)));
        }
        if (key_hit(0x28)) {                                   /* L */
            SaveData s;
            BOOL ok = file_read(SAVE_FILE, &s, sizeof(s)) == (LONG)sizeof(s) &&
                      s.magic[0] == 'S' && s.magic[3] == '1';
            if (ok && s.level != level) ok = load_level(s.level);
            if (ok) { level = s.level; px = s.px; py = s.py; coins = s.coins; vy = 0; }
            feedback(ok);
        }
        if (flash && --flash == 0) REGW(COLOR00) = palette[0];

        /* --- movement, as in 03_tilemap --- */
        if (j & JOY_LEFT)  dx = -2;
        if (j & JOY_RIGHT) dx = 2;
        if (dx && px + dx >= 0 && px + dx <= WORLD_W - 16 &&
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
        if (py > 256) { px = 40; py = 100; vy = 0; }

        /* --- coins: take the tile out of the map and redraw it --- */
        {
            WORD cx = (WORD)((px + 8) >> 4), cy = (WORD)((py + 8) >> 4);
            if (tilemap_get(&tm, cx, cy) == T_COIN) {
                tilemap_set(&tm, (UWORD)cx, (UWORD)cy, 0);
                tilemap_draw_tile(&tm, &world, (UWORD)cx, (UWORD)cy,
                                  (UWORD)(cx * TILE_SIZE), (UWORD)(cy * TILE_SIZE));
                coins++;
            }
        }

        cam = (WORD)(px - 152);
        if (cam < 0) cam = 0;
        if (cam > WORLD_W - 336) cam = WORLD_W - 336;
        player.x = (WORD)(px - cam);
        player.y = py;

        display_show(&world, (UWORD)cam, 0);
        spr_mux_update();
        sys_wait_vbl();
    }

    sys_exit();
    return 0;
}
