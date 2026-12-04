#include "input.h"
#include "sys.h"

UWORD joy_read(UBYTE port)
{
    UWORD d = port ? REGW(JOY1DAT) : REGW(JOY0DAT);
    UWORD r = 0;
    if (d & 0x0002) r |= JOY_RIGHT;
    if (d & 0x0200) r |= JOY_LEFT;
    if (((d >> 1) ^ d) & 0x0001) r |= JOY_DOWN;
    if (((d >> 1) ^ d) & 0x0100) r |= JOY_UP;
    UWORD pot;
    if (!(CIAA_PRA & (port ? 0x80 : 0x40))) r |= JOY_FIRE;
    REGW(POTGO) = 0xff00;       /* the 4 pot lines as outputs, high; a button pulls its line low */
    pot = REGW(POTGOR);
    if (!(pot & (port ? 0x4000 : 0x0400))) r |= JOY_FIRE2;   /* DATRY / DATLY */
    if (!(pot & (port ? 0x1000 : 0x0100))) r |= JOY_FIRE3;   /* DATRX / DATLX */
    return r;
}

BOOL mouse_left(void) { return !(CIAA_PRA & 0x40); }

BOOL key_down(UBYTE rawkey) { return key_state[rawkey & 0x7f]; }

BOOL key_hit(UBYTE rawkey)
{
    UBYTE k = (UBYTE)(rawkey & 0x7f);
    if (!key_pressed[k])
        return 0;
    key_pressed[k] = 0;
    return 1;
}
