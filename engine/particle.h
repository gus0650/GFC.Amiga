/* particle.h - CPU pixel particles: sparks, explosions, fountains.
   The game owns the pool (an array of Particle). Positions and speeds are
   in 1/16 pixel (PART_FIX). Each drawn pixel remembers the colour under
   it, so part_erase() restores any background exactly; with double
   buffering every buffer keeps its own record (buf 0 or 1). */
#ifndef PARTICLE_H
#define PARTICLE_H
#include "display.h"

#define PART_FIX 16                    /* 1 pixel = 16 units */

typedef struct {
    WORD  x, y;                        /* position, 1/16 pixel */
    WORD  dx, dy;                      /* speed, 1/16 pixel per frame */
    UWORD life, life0;                 /* frames left (0 = free), at start */
    ULONG at[2];                       /* per buffer: byte offset + 1 of the drawn pixel, 0 = none */
    UBYTE bit[2], old[2];              /* per buffer: pixel bit and the colour that was there */
} Particle;

typedef struct {
    Particle    *p;
    UWORD        max;
    WORD         gravity;              /* added to dy every frame, 1/16 pixel */
    const UBYTE *ramp;                 /* colours from new to old */
    UWORD        nramp;
    WORD         x0, y0, x1, y1;       /* particles outside this box (pixels) die */
} ParticleSys;

void      part_init(ParticleSys *ps, Particle *pool, UWORD max,
                    const UBYTE *ramp, UWORD nramp);
void      part_bounds(ParticleSys *ps, WORD x0, WORD y0, WORD x1, WORD y1);
Particle *part_emit(ParticleSys *ps, WORD x, WORD y, WORD dx, WORD dy, UWORD life);
                                       /* x, y in pixels; NULL if the pool is full */
void      part_burst(ParticleSys *ps, WORD x, WORD y, UWORD count, UWORD speed, UWORD life);
                                       /* count particles in random directions, speed up to
                                          'speed' (1/16 px/frame), life +-25 % */
void      part_update(ParticleSys *ps);              /* move, gravity, age: once per frame */
void      part_erase(ParticleSys *ps, Bitmap *bm, UWORD buf);  /* restore what buf showed */
void      part_draw(ParticleSys *ps, Bitmap *bm, UWORD buf);   /* plot live particles */
UWORD     part_count(const ParticleSys *ps);         /* live particles */
#endif
