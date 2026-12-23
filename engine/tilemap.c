#include "tilemap.h"
#include "blit.h"
#include "file.h"
#include "sys.h"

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

BOOL tilemap_hit(const Tilemap *tm, const Bob *bob, const Bitmap *mask,
                 WORD x, WORD y)
{
    /* all in 16 bit: 32 bit sums are slow on the 68000 */
    UWORD px = (UWORD)x, py = (UWORD)y, w = bob->w, h = bob->h;
    UWORD cols, rows, i;
    const UBYTE *row;

    /* as unsigned numbers, negative positions are too big as well */
    if (px > (UWORD)(mask->w - w) || py > (UWORD)(mask->h - h)) return 0;

    row  = tm->map + mul16(py >> 4, tm->w) + (UWORD)(px >> 4);
    cols = (UWORD)((UWORD)((px & 15) + w + 15) >> 4);
    rows = (UWORD)((UWORD)((py & 15) + h + 15) >> 4);
    for (; rows; rows--, row += tm->w)
        for (i = 0; i < cols; i++)
            if (row[i]) return blit_hit(bob, mask, x, y);
    return 0;
}

BOOL tilemap_load(Tilemap *tm, const Bitmap *tiles, const char *name,
                  UWORD w, UWORD h)
{
    ULONG size;
    UBYTE *f = (UBYTE *)file_load(name, &size, MEM_ANY);

    if (!f) return 0;
    if (size != (ULONG)w * h) {
        sys_free(f);
        return 0;
    }
    tilemap_init(tm, tiles, f, w, h);
    return 1;
}

BOOL tiles_from_sheet(Bitmap *strip, const Bitmap *sheet, UWORD count)
{
    UWORD cols = (UWORD)(sheet->w / TILE_SIZE), rows = (UWORD)(sheet->h / TILE_SIZE), i;
    void *mem;

    if (!cols || !rows) return 0;
    if (count == 0 || count > cols * rows) count = (UWORD)(cols * rows);
    mem = sys_alloc(BM_BYTES(TILE_SIZE, (ULONG)count * TILE_SIZE, sheet->depth), MEM_CHIP);
    if (!mem) return 0;
    bm_init(strip, mem, TILE_SIZE, (UWORD)(count * TILE_SIZE), sheet->depth);
    for (i = 0; i < count; i++)
        blit_copy(sheet, (UWORD)((i % cols) * TILE_SIZE), (UWORD)((i / cols) * TILE_SIZE),
                  strip, 0, (UWORD)(i * TILE_SIZE), TILE_SIZE, TILE_SIZE);
    blit_wait();
    return 1;
}
