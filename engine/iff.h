/* iff.h - load IFF ILBM pictures (Deluxe Paint, Personal Paint, GrafX2,
   tools/png2iff.py) into an interleaved chip-RAM Bitmap */
#ifndef IFF_H
#define IFF_H
#include "display.h"
#include "audio.h"

/* Loads the picture into new chip RAM (free with sys_free(bm->data)).
   palette (may be NULL) receives up to 32 colours as 0xRGB,
   ncolours (may be NULL) how many the file had.
   Supports 1-6 planes, uncompressed or ByteRun1, with or without a
   mask plane (the mask is skipped). A HAM or EHB picture (CAMG chunk)
   sets bm->flags, so display_init shows it in that mode.
   Returns 0 on error. */
BOOL iff_load(const char *name, Bitmap *bm, UWORD *palette, UWORD *ncolours);
/* Load only the palette (CMAP) of an IFF ILBM: a picture, or a palette
   file that has a CMAP but no picture data. palette gets up to 32
   colours as 0xRGB; ncolours (may be NULL) how many. Use it with
   pal_set(0, palette, n). Returns 0 on error or if there is no CMAP. */
BOOL iff_load_palette(const char *name, UWORD *palette, UWORD *ncolours);

/* Load an IFF 8SVX sound into chip RAM (free with sys_free(snd->data)).
   Uncompressed or Fibonacci-delta. For multi-octave instruments only the
   first octave is used. The one-shot part and the loop (repeat) part come
   from the file, as do the sample rate (-> period) and the volume.
   Returns 0 on error. */
BOOL iff_load_sound(const char *name, Sound *snd);
#endif
