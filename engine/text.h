/* text.h - 8x8 text with the built-in font, drawn by the CPU into any
   interleaved Bitmap. Characters: ASCII 32-95 (space, punctuation,
   digits, A-Z); lower case is drawn as upper case, anything else as a
   space. */
#ifndef TEXT_H
#define TEXT_H
#include "display.h"

#define TEXT_TRANSPARENT 0xff   /* as bg: draw the letters only */

/* Draw s at (x, y). x is rounded down to a multiple of 8. fg/bg are
   colour numbers; with a bg colour every character cell is filled, so
   new text overwrites old text without clearing first. Stops at the
   right edge of the bitmap. */
void text_draw(Bitmap *bm, UWORD x, UWORD y, const char *s, UBYTE fg, UBYTE bg);

/* Draw value right-aligned in a field of digits characters with leading
   zeros (digits 1-10). Without sprintf. */
void text_number(Bitmap *bm, UWORD x, UWORD y, ULONG value, UWORD digits,
                 UBYTE fg, UBYTE bg);

/* 8x8 glyph bitmap of a character (8 bytes, top row first) */
const UBYTE *text_glyph(char c);
#endif
