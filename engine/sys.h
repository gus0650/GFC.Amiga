/* sys.h - take over / give back the machine, frame sync, memory, random */
#ifndef SYS_H
#define SYS_H
#include "hw.h"

/* Call sys_init() first and sys_exit() before main() returns.
   sys_init() returns 0 if graphics.library can't be opened. */
BOOL  sys_init(void);
void  sys_exit(void);

extern volatile ULONG sys_frame_count;    /* +1 every vertical blank */
extern void (*sys_vbl_hook)(void);        /* optional, runs in the VBL interrupt */
extern volatile UBYTE key_state[128];     /* 1 = raw key held (see input.h) */
extern volatile UBYTE key_pressed[128];   /* set on key down, cleared by key_hit() */

void  sys_wait_vbl(void);                 /* wait for the next vertical blank */
void  sys_wait_line(UWORD line);          /* wait for raster line 0..312 */

/* Chip RAM at run time (alternative to static __chip arrays).
   Freed automatically by sys_exit(). Returns NULL when out of memory. */
void *sys_alloc_chip(ULONG bytes);

UWORD sys_rand(void);                     /* 16-bit xorshift */
void  sys_srand(UWORD seed);
#endif
