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

BOOL joy_quit(void)
{
    static BOOL held;
    static ULONG since;
    if (!(joy_read(1) & JOY_FIRE2)) {
        held = 0;
        return 0;
    }
    if (!held) {
        held = 1;
        since = sys_frame_count;
    }
    return sys_frame_count - since >= 2UL * sys_frame_rate();
}

BOOL mouse_left(void) { return !(CIAA_PRA & 0x40); }

static BOOL mouse_pot(UWORD bit)
{
    REGW(POTGO) = 0xff00;
    return !(REGW(POTGOR) & bit);
}

BOOL mouse_right(void)  { return mouse_pot(0x0400); }   /* DATLY, pin 9 */
BOOL mouse_middle(void) { return mouse_pot(0x0100); }   /* DATLX, pin 5 */

WORD mouse_x, mouse_y, mouse_dx, mouse_dy;
static WORD mouse_x0, mouse_y0, mouse_x1 = -1, mouse_y1;
static UWORD mouse_last;
static BOOL mouse_started;

static void mouse_clamp(void)
{
    if (mouse_x1 < 0)                       /* first use: whole screen */
        mouse_bounds(0, 0, 319, (WORD)(SCREEN_H - 1));
    if (mouse_x < mouse_x0) mouse_x = mouse_x0;
    if (mouse_x > mouse_x1) mouse_x = mouse_x1;
    if (mouse_y < mouse_y0) mouse_y = mouse_y0;
    if (mouse_y > mouse_y1) mouse_y = mouse_y1;
}

void mouse_bounds(WORD x0, WORD y0, WORD x1, WORD y1)
{
    mouse_x0 = x0; mouse_y0 = y0; mouse_x1 = x1; mouse_y1 = y1;
    mouse_clamp();
}

void mouse_set(WORD x, WORD y)
{
    mouse_x = x; mouse_y = y;
    mouse_clamp();
}

void mouse_update(void)
{
    UWORD d = REGW(JOY0DAT);                /* y counter in the high byte, x in the low byte */
    if (!mouse_started) {                   /* first call: no jump, start in the middle */
        mouse_started = 1;
        mouse_last = d;
        if (mouse_x1 < 0) mouse_set(160, (WORD)(SCREEN_H / 2));
        mouse_dx = mouse_dy = 0;
        return;
    }
    mouse_dx = (BYTE)((d & 0xff) - (mouse_last & 0xff));         /* counters wrap at 256 */
    mouse_dy = (BYTE)((d >> 8) - (mouse_last >> 8));
    mouse_last = d;
    mouse_x = (WORD)(mouse_x + mouse_dx);
    mouse_y = (WORD)(mouse_y + mouse_dy);
    mouse_clamp();
}

BOOL key_down(UBYTE rawkey) { return key_state[rawkey & 0x7f]; }

BOOL key_hit(UBYTE rawkey)
{
    UBYTE k = (UBYTE)(rawkey & 0x7f);
    if (!key_pressed[k])
        return 0;
    key_pressed[k] = 0;
    return 1;
}
