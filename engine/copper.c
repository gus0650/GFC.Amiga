#include "copper.h"

static UWORD *cp;
static BOOL past255;

void cop_begin(UWORD *chipbuf)
{
    cp = chipbuf;
    past255 = 0;
}

void cop_move(UWORD reg, UWORD val)
{
    *cp++ = reg;
    *cp++ = val;
}

void cop_wait(UWORD y, UWORD x)
{
    if (y > 255 && !past255) {           /* wait for end of line 255 first */
        *cp++ = 0xffdf;
        *cp++ = 0xfffe;
        past255 = 1;
    }
    *cp++ = (UWORD)(((y & 0xff) << 8) | (x & 0xfe) | 1);
    *cp++ = 0xfffe;
}

void cop_end(void)
{
    *cp++ = 0xffff;
    *cp++ = 0xfffe;
}

void cop_jump(const UWORD *list)
{
    cop_move(COP2LC, (UWORD)((ULONG)list >> 16));
    cop_move(COP2LC + 2, (UWORD)(ULONG)list);
    cop_move(COPJMP2, 0);
}

UWORD *cop_pos(void) { return cp; }

void cop_start(UWORD *list)
{
    REGL(COP1LC) = (ULONG)list;
    REGW(COPJMP1) = 0;
    REGW(DMACON) = DMAF_SETCLR | DMAF_MASTER | DMAF_COPPER;
}
