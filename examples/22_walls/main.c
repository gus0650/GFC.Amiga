/* 22_walls - pixel-exact collision of bobs with a tile map: balls bounce off
   square and round tiles. tilemap_hit() looks at the tiles first and starts
   the blitter only near a wall. ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define NBALLS 8
#define DEPTH  2
#define MAP_W  20
#define MAP_H  16                       /* the last row is not visible on NTSC */

enum { T_AIR, T_WALL, T_DISC, NTILES };

static const UWORD palette[4] = { 0x124, 0x59c, 0xfff, 0xfb0 };
static const char *art[MAP_H] = {
    "####################", "#                  #", "#    o       ##    #",
    "#            ##    #", "#  ###   o         #", "#            o     #",
    "#      o        o  #", "#                  #", "#   o     ####     #",
    "#                o #", "#      o           #", "#  ##        o     #",
    "#  ##   o       ## #", "#                  #", "####################",
    "####################"
};
static UBYTE map[MAP_W * MAP_H];

typedef struct { WORD x, y, dx, dy; WORD oldx[2], oldy[2]; } Ball;

/* 16x16 disc, h lines below y0 in bm; bm is 16 pixels wide */
static void make_disc(Bitmap *bm, WORD y0, WORD radius, UBYTE colour)
{
    WORD x, y;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            WORD dx = (WORD)(x * 2 - 15), dy = (WORD)(y * 2 - 15);
            if (dx * dx + dy * dy < radius * radius * 4) bm_plot(bm, x, (WORD)(y0 + y), colour);
        }
}

static BOOL new_bitmap(Bitmap *bm, UWORD w, UWORD h, UWORD depth)
{
    void *mem = sys_alloc_chip(BM_BYTES(w, h, depth));
    if (!mem) return 0;
    bm_init(bm, mem, w, h, depth);
    return 1;
}

int main(void)
{
    Bitmap tiles, bg, buf[2], walls, img, imgmask;
    Tilemap tm;
    Bob bob;
    Ball b[NBALLS];
    UWORD i, x, y, cur = 0;

    if (!sys_init()) return 20;
    if (!new_bitmap(&tiles, 16, NTILES * 16, DEPTH) || !new_bitmap(&bg, 320, 256, DEPTH) ||
        !new_bitmap(&buf[0], 320, 256, DEPTH) || !new_bitmap(&buf[1], 320, 256, DEPTH) ||
        !new_bitmap(&walls, 320, 256, 1) || !new_bitmap(&img, 16, 16, DEPTH) ||
        !new_bitmap(&imgmask, 16, 16, DEPTH)) {
        sys_exit();
        return 20;
    }

    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) bm_plot(&tiles, (WORD)x, (WORD)(T_WALL * 16 + y), 1);
    make_disc(&tiles, T_DISC * 16, 8, 1);
    make_disc(&img, 0, 5, 3);
    bob_make_mask((UWORD *)img.data, (UWORD *)imgmask.data, 16, 16, DEPTH);
    bob.img = (UWORD *)img.data; bob.mask = (UWORD *)imgmask.data;
    bob.w = 16; bob.h = 16; bob.depth = DEPTH;

    for (y = 0; y < MAP_H; y++)
        for (x = 0; x < MAP_W; x++)
            map[y * MAP_W + x] = (UBYTE)(art[y][x] == '#' ? T_WALL : art[y][x] == 'o' ? T_DISC : T_AIR);

    display_init(&buf[0], 0);
    pal_set(0, palette, 4);
    display_on();

    tilemap_init(&tm, &tiles, map, MAP_W, MAP_H);
    tilemap_draw(&tm, &bg, 0, 0, MAP_W, MAP_H);
    blit_copy(&bg, 0, 0, &buf[0], 0, 0, 320, 256);
    blit_copy(&bg, 0, 0, &buf[1], 0, 0, 320, 256);
    blit_wait();
    bm_make_mask(&walls, &bg);              /* every drawn pixel is a wall */

    for (i = 0; i < NBALLS; i++) {
        do {
            b[i].x = (WORD)(16 + sys_rand() % 272);
            b[i].y = (WORD)(16 + sys_rand() % 192);
        } while (tilemap_hit(&tm, &bob, &walls, b[i].x, b[i].y));
        b[i].dx = (WORD)((i & 1) ? 1 : -1);
        b[i].dy = (WORD)((i & 2) ? 1 : -1);
        b[i].oldx[0] = b[i].oldx[1] = -1;
    }

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        Bitmap *back = &buf[cur];

        for (i = 0; i < NBALLS; i++)
            if (b[i].oldx[cur] >= 0)
                blit_restore(&bg, back, &bob, b[i].oldx[cur], b[i].oldy[cur]);

        for (i = 0; i < NBALLS; i++) {
            Ball *p = &b[i];

            /* one direction at a time, so we know which one hits */
            if (tilemap_hit(&tm, &bob, &walls, (WORD)(p->x + p->dx), p->y)) p->dx = (WORD)-p->dx;
            else p->x = (WORD)(p->x + p->dx);
            if (tilemap_hit(&tm, &bob, &walls, p->x, (WORD)(p->y + p->dy))) p->dy = (WORD)-p->dy;
            else p->y = (WORD)(p->y + p->dy);

            blit_bob(back, &bob, p->x, p->y);
            p->oldx[cur] = p->x;
            p->oldy[cur] = p->y;
        }
        blit_wait();
        display_show(back, 0, 0);
        sys_wait_vbl();
        cur ^= 1;
    }

    sys_exit();
    return 0;
}
