/* tilemap.h - 16x16 tile maps drawn with the blitter */
#ifndef TILEMAP_H
#define TILEMAP_H
#include "display.h"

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
UBYTE tilemap_at_pixel(const Tilemap *tm, WORD px, WORD py);
BOOL  tilemap_rect_solid(const Tilemap *tm, WORD x, WORD y, WORD w, WORD h,
                         UBYTE solid_from);
#endif
