/* sys.h - take over / give back the machine, frame sync, memory, random */
#ifndef SYS_H
#define SYS_H
#include "hw.h"

/* Call sys_init() first and sys_exit() before main() returns.
   sys_init() returns 0 if graphics.library can't be opened. */
BOOL  sys_init(void);
void  sys_exit(void);

/* Hand the machine back to AmigaOS for a moment (disk access, DOS) and
   take it again. The display keeps running. The file functions do this
   for you, so you rarely need these. Calls may not be nested. */
void  sys_os_resume(void);
void  sys_os_pause(void);
BOOL  sys_is_taken(void);                 /* between sys_init and sys_exit */
void *sys_dosbase(void);          /* dos.library base for your own OS calls; opened on first use */

/* PAL or NTSC machine, from graphics.library (valid after sys_init):
     if (sys_is_pal()) ...       SCREEN_H: 256 on PAL, 200 on NTSC
     sys_frame_rate()            50 on PAL, 60 on NTSC (frames per second) */
BOOL  sys_is_pal(void);
BOOL  sys_is_ntsc(void);
UWORD sys_frame_rate(void);

extern volatile ULONG sys_frame_count;    /* +1 every vertical blank */
extern void (*sys_vbl_hook)(void);        /* optional, runs in the VBL interrupt */
extern volatile UBYTE key_state[128];     /* 1 = raw key held (see input.h) */
extern volatile UBYTE key_pressed[128];   /* set on key down, cleared by key_hit() */

void  sys_wait_vbl(void);                 /* wait for the next vertical blank */
void  sys_wait_line(UWORD line);          /* wait for raster line 0..312 */

/* Memory. Works before sys_init() too. Everything still allocated is
   freed by sys_exit(). Returns NULL when out of memory. */
#define MEM_ANY  0
#define MEM_CHIP 1
void *sys_alloc(ULONG bytes, UWORD where);   /* cleared */
void *sys_alloc_chip(ULONG bytes);           /* = sys_alloc(bytes, MEM_CHIP) */
void  sys_free(void *p);

UWORD sys_rand(void);                     /* 16-bit xorshift */
void  sys_srand(UWORD seed);
#endif
