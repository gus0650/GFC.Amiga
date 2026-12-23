/* copper.h - build copper lists in chip memory */
#ifndef COPPER_H
#define COPPER_H
#include "hw.h"

void   cop_begin(UWORD *chipbuf);          /* start writing at chipbuf */
void   cop_move(UWORD reg, UWORD val);     /* MOVE val -> custom register */
void   cop_wait(UWORD y, UWORD x);         /* WAIT for raster y (0..312), x (0..226) */
void   cop_end(void);                      /* end of list */
void   cop_jump(const UWORD *list);        /* go on in another list, instead of cop_end() */
UWORD *cop_pos(void);                      /* current write position */
void   cop_start(UWORD *list);             /* point COP1LC at list, enable copper DMA */

/* y is a raster line: the top of the PAL display window is line 0x2c (44),
   so screen line s is raster line s + 0x2c. */
#define COP_SCREEN_Y(s) ((s) + 0x2c)

#endif
