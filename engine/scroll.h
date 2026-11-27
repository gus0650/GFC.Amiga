/* scroll.h - horizontal scrolling over tile maps wider than the screen.
 *
 * The bitmap holds a ring of SCROLL_COLS tile columns twice side by side
 * (plus a margin). The view moves through it with DISPLAY_HSCROLL and
 * jumps back seamlessly; only map columns entering the view are drawn.
 * Each screen buffer (1 or 2, passed by the game) keeps track of the
 * columns it holds, so double-buffered games work too.
 *
 * Bitmaps: SCROLL_BM_WIDTH wide, at least map height * 16 high, same
 * depth as the tiles. Display with display_init(bm, DISPLAY_HSCROLL).
 * Speed: any, but more than 16 pixels per frame redraws more columns.
 */
#ifndef SCROLL_H
#define SCROLL_H
#include "tilemap.h"

#define SCROLL_COLS     22                          /* ring size in columns */
#define SCROLL_PERIOD   (SCROLL_COLS * TILE_SIZE)   /* 352 */
#define SCROLL_BM_WIDTH (SCROLL_PERIOD + 336 + 32)  /* 720: 2 rings + bob margin */

typedef struct {
    const Tilemap *tm;
    Bitmap *buf[2];
    UWORD   nbuf;
    WORD    lo[2], hi[2];      /* map columns held per buffer (inclusive), lo > hi = none */
    UWORD   camx;              /* world x of the left screen edge */
    UWORD   maxx;              /* largest camx */
    UWORD   pf;                /* dual playfield: 1 or 2; 0 = single playfield */
} Scroller;

/* bufs: nbuf (1 or 2) bitmaps the game draws into and shows. */
void  scroll_init(Scroller *s, const Tilemap *tm, Bitmap **bufs, UWORD nbuf);

/* Dual playfield: scroll playfield pf (1 or 2) instead of the single one. */
void  scroll_use_playfield(Scroller *s, UWORD pf);

/* Set the camera (clamped to the map). */
void  scroll_set(Scroller *s, WORD camx);

/* Bring buffer b up to date for the camera: draws the columns it misses. */
void  scroll_update(Scroller *s, UWORD b);

/* Show buffer b at the camera position (takes effect next frame). */
void  scroll_show(Scroller *s, UWORD b);

/* Bitmap x in buffer b's bitmap for a world x near the screen (for bobs). */
WORD  scroll_bm_x(const Scroller *s, WORD worldx);

/* Redraw the map tiles under a world rectangle in buffer b, e.g. to erase
   a bob. Only columns the buffer holds are touched. Call before
   scroll_update in the frame. */
void  scroll_redraw_rect(Scroller *s, UWORD b, WORD wx, WORD wy, UWORD w, UWORD h);

/* Mark all buffers as empty (e.g. after loading another level). */
void  scroll_reset(Scroller *s);
#endif
