#include "tilemap.h"
#include "blit.h"

void tilemap_init(Tilemap *tm, const Bitmap *tiles, UBYTE *map, UWORD w, UWORD h)
{
    tm->tiles = tiles;
    tm->map = map;
    tm->w = w;
    tm->h = h;
}

UBYTE tilemap_get(const Tilemap *tm, WORD tx, WORD ty)
{
    if (tx < 0 || ty < 0 || tx >= (WORD)tm->w || ty >= (WORD)tm->h)
        return 0;
    return tm->map[(UWORD)ty * tm->w + (UWORD)tx];
}

void tilemap_set(Tilemap *tm, UWORD tx, UWORD ty, UBYTE tile)
{
    if (tx < tm->w && ty < tm->h)
        tm->map[ty * tm->w + tx] = tile;
}

void tilemap_draw_tile(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty,
                       UWORD dx, UWORD dy)
{
    UBYTE t = tilemap_get(tm, (WORD)tx, (WORD)ty);
    blit_copy(tm->tiles, 0, (UWORD)(t * TILE_SIZE), dst, dx, dy,
              TILE_SIZE, TILE_SIZE);
}

void tilemap_draw(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty,
                  UWORD tw, UWORD th)
{
    UWORD x, y;
    for (y = ty; y < ty + th; y++)
        for (x = tx; x < tx + tw; x++)
            tilemap_draw_tile(tm, dst, x, y, (UWORD)(x * TILE_SIZE),
                              (UWORD)(y * TILE_SIZE));
}

UBYTE tilemap_at_pixel(const Tilemap *tm, WORD px, WORD py)
{
    if (px < 0 || py < 0) return 0;
    return tilemap_get(tm, (WORD)(px >> 4), (WORD)(py >> 4));
}

BOOL tilemap_rect_solid(const Tilemap *tm, WORD x, WORD y, WORD w, WORD h,
                        UBYTE solid_from)
{
    WORD tx, ty;
    WORD tx0 = (WORD)(x >> 4), tx1 = (WORD)((x + w - 1) >> 4);
    WORD ty0 = (WORD)(y >> 4), ty1 = (WORD)((y + h - 1) >> 4);
    for (ty = ty0; ty <= ty1; ty++)
        for (tx = tx0; tx <= tx1; tx++)
            if (tilemap_get(tm, tx, ty) >= solid_from)
                return 1;
    return 0;
}
