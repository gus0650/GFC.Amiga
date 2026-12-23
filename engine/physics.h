/* physics.h - round objects that move and bounce off each other (circle
   colliders). Positions, speeds and radii are in 1/16 pixel (PHYS_FIX), like
   the particles. Needs no square root and no tables. */
#ifndef PHYSICS_H
#define PHYSICS_H
#include "hw.h"

#define PHYS_FIX   16                  /* 1 pixel = 16 units */
#define PHYS_FIXED 0                   /* mass of an object nothing can move */

typedef struct {
    WORD  x, y;                        /* centre, 1/16 pixel */
    WORD  dx, dy;                      /* speed, 1/16 pixel per frame */
    UWORD r;                           /* radius, 1/16 pixel; two together at most 181 pixels.
                                          0 = this object is not there */
    UWORD mass;                        /* 1-255, or PHYS_FIXED */
} Body;

void phys_move(Body *b);                       /* one frame: add the speed */
BOOL phys_hit(const Body *a, const Body *b);   /* do the circles overlap? */

/* If the circles overlap and move towards each other, they bounce: both get
   their new speeds from the masses (like billiard balls, no speed is lost).
   Returns 1 if they bounced. */
BOOL phys_bounce(Body *a, Body *b);

/* The same for every pair in list[0..n-1], much faster than a loop of your
   own. Once per frame. hit (may be NULL) is called for every pair that
   bounced, a is the one earlier in the list. Returns how many bounced. */
UWORD phys_bounce_all(Body *list, UWORD n, void (*hit)(Body *a, Body *b));
#endif
