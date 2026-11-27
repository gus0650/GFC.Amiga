/* iff.h - load IFF ILBM pictures (Deluxe Paint, Personal Paint, GrafX2,
   tools/png2iff.py) into an interleaved chip-RAM Bitmap */
#ifndef IFF_H
#define IFF_H
#include "display.h"

/* Loads the picture into new chip RAM (free with sys_free(bm->data)).
   palette (may be NULL) receives up to 32 colours as 0xRGB,
   ncolours (may be NULL) how many the file had.
   Supports 1-5 planes, uncompressed or ByteRun1, with or without a
   mask plane (the mask is skipped). Returns 0 on error. */
BOOL iff_load(const char *name, Bitmap *bm, UWORD *palette, UWORD *ncolours);
#endif
