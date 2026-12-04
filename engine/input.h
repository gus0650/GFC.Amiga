/* input.h - joysticks, mouse buttons, keyboard */
#ifndef INPUT_H
#define INPUT_H
#include "hw.h"

#define JOY_UP    0x01
#define JOY_DOWN  0x02
#define JOY_LEFT  0x04
#define JOY_RIGHT 0x08
#define JOY_FIRE  0x10
#define JOY_FIRE2 0x20          /* 2nd button (pin 9), e.g. Sega pad C */
#define JOY_FIRE3 0x40          /* 3rd button (pin 5), rare on sticks */

UWORD joy_read(UBYTE port);     /* port 1 = joystick port, 0 = mouse port */
BOOL  mouse_left(void);
BOOL  key_down(UBYTE rawkey);   /* raw key held now */
BOOL  key_hit(UBYTE rawkey);    /* pressed since the last key_hit() call;
                                   catches taps shorter than a frame */

/* raw key codes */
#define KEY_ESC    0x45
#define KEY_SPACE  0x40
#define KEY_RETURN 0x44
#define KEY_UP     0x4c
#define KEY_DOWN   0x4d
#define KEY_RIGHT  0x4e
#define KEY_LEFT   0x4f
#define KEY_F1     0x50
#define KEY_P      0x19
#define KEY_Q      0x10
#define KEY_A      0x20
#define KEY_Z      0x31
#endif
