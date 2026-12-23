/* tilemap.h - 16x16 tile maps drawn with the blitter */
#ifndef TILEMAP_H
#define TILEMAP_H
#include "display.h"
#include "blit.h"

#define TILE_SIZE 16

/* tiles: a Bitmap 16 pixels wide holding all tiles stacked vertically
   (tile n at y = n*16), same depth as the target bitmap. */
typedef struct {
    const Bitmap *tiles;
    UBYTE *map;          /* w*h tile numbers, row by row */
    UWORD  w, h;         /* size in tiles */
} Tilemap;

void  tilemap_init(Tilemap *tm, const Bitmap *tiles, UBYTE *map, UWORD w, UWORD h);
UBYTE tilemap_get(const Tilemap *tm, WORD tx, WORD ty);      /* 0 outside */
void  tilemap_set(Tilemap *tm, UWORD tx, UWORD ty, UBYTE tile);

/* Draw tile (tx,ty) of the map into dst at (dx,dy) pixels (dx multiple of 16). */
void  tilemap_draw_tile(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty,
                        UWORD dx, UWORD dy);
/* Draw tw x th tiles starting at map tile (tx,ty) to the same tile
   position in dst (dst pixel = tile * 16). */
void  tilemap_draw(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty,
                   UWORD tw, UWORD th);

/* Tile under a pixel position, and "does this rectangle touch any tile
   numbered >= solid_from?" for movement collision. */
/* Load a map file: raw tile numbers, one byte per tile, row by row, no
   header. The file must be exactly w*h bytes. The map memory is freed by
   sys_exit() (or sys_free(tm->map)). Returns 0 on error. */
BOOL  tilemap_load(Tilemap *tm, const Bitmap *tiles, const char *name,
                   UWORD w, UWORD h);

/* Turn a tile sheet (tiles side by side in rows, e.g. a 320x256 picture
   from iff_load) into the vertical strip a Tilemap uses. count = number
   of tiles to take, 0 = all. Allocates chip RAM for the strip. */
BOOL  tiles_from_sheet(Bitmap *strip, const Bitmap *sheet, UWORD count);

UBYTE tilemap_at_pixel(const Tilemap *tm, WORD px, WORD py);
BOOL  tilemap_rect_solid(const Tilemap *tm, WORD x, WORD y, WORD w, WORD h,
                         UBYTE solid_from);

/* Pixel-exact: does the bob at (x, y) touch the map? mask is the whole map
   drawn with tilemap_draw() and turned into a mask by bm_make_mask(). Tile 0
   must be empty: if the bob covers only tiles 0, there is no blit at all,
   which is much faster than blit_hit(). 0 if not fully inside the mask. */
BOOL tilemap_hit(const Tilemap *tm, const Bob *bob, const Bitmap *mask,
                 WORD x, WORD y);
#endif
