/* 04_bobs - 10 blitter objects (32x24, 16 colours) bouncing over a
   background, double buffered. ESC or left mouse button: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define NBOBS 10
#define BW 32
#define BH 24
#define DEPTH 4

static const UWORD palette[16] = {
    0x112, 0x223, 0x334, 0x445, 0xf00, 0xf60, 0xfa0, 0xfe0,
    0x0c4, 0x0ce, 0x06f, 0x84f, 0xf4c, 0xfff, 0xaaa, 0x555
};

typedef struct { WORD x, y, dx, dy; WORD oldx[2], oldy[2]; } Mover;

static void make_background(Bitmap *bm)
{
    UWORD y, x, p;
    for (y = 0; y < bm->h; y++)
        for (p = 0; p < bm->depth; p++) {
            UBYTE *row = bm_row(bm, y, p);
            for (x = 0; x < bm->bpr; x++) {
                UWORD c = (UWORD)((((x >> 1) + (y >> 4)) & 1) ? 1 : 2);   /* checker */
                if ((y & 15) == 0) c = 3;
                row[x] = (UBYTE)((c & (1 << p)) ? 0xff : 0x00);
            }
        }
}

static void make_bob(UWORD *img, UWORD colour)
{
    UWORD x, y, p, wpr = BW / 16;
    for (y = 0; y < BH; y++)
        for (x = 0; x < BW; x++) {
            WORD dx = (WORD)(x * 2 - BW + 1), dy = (WORD)(y * 2 - BH + 1);
            LONG d = (LONG)dx * dx * 9 / 16 + (LONG)dy * dy;
            UWORD c = 0;
            if (d < 23 * 23) c = colour;
            if (d < 10 * 10 && dx < 0 && dy < 0) c = 13;           /* highlight */
            for (p = 0; p < DEPTH; p++)
                if (c & (1 << p))
                    img[(y * DEPTH + p) * wpr + (x >> 4)] |= (UWORD)(0x8000 >> (x & 15));
        }
}

int main(void)
{
    Bitmap bg, buf[2];
    Bob bobs[4];
    Mover m[NBOBS];
    ULONG bmsize = BM_BYTES(320, 256, DEPTH);
    ULONG bobwords = (BW / 16) * BH * DEPTH;
    void *mem[3];
    UWORD i, cur = 0, k;

    if (!sys_init()) return 20;
    for (i = 0; i < 3; i++) mem[i] = sys_alloc_chip(bmsize);
    if (!mem[0] || !mem[1] || !mem[2]) { sys_exit(); return 20; }

    bm_init(&bg, mem[0], 320, 256, DEPTH);
    bm_init(&buf[0], mem[1], 320, 256, DEPTH);
    bm_init(&buf[1], mem[2], 320, 256, DEPTH);
    make_background(&bg);

    for (k = 0; k < 4; k++) {               /* 4 colours of bob */
        UWORD *img  = (UWORD *)sys_alloc_chip(bobwords * 2);
        UWORD *mask = (UWORD *)sys_alloc_chip(bobwords * 2);
        if (!img || !mask) { sys_exit(); return 20; }
        make_bob(img, (UWORD)(4 + k * 2));
        bob_make_mask(img, mask, BW, BH, DEPTH);
        bobs[k].img = img; bobs[k].mask = mask;
        bobs[k].w = BW; bobs[k].h = BH; bobs[k].depth = DEPTH;
    }

    display_init(&buf[0], 0);
    pal_set(0, palette, 16);
    display_on();
    blit_copy(&bg, 0, 0, &buf[0], 0, 0, 320, 128);   /* h*depth <= 1024 */
    blit_copy(&bg, 0, 128, &buf[0], 0, 128, 320, 128);
    blit_copy(&bg, 0, 0, &buf[1], 0, 0, 320, 128);
    blit_copy(&bg, 0, 128, &buf[1], 0, 128, 320, 128);

    for (i = 0; i < NBOBS; i++) {
        m[i].x = (WORD)(sys_rand() % (320 - BW - 16));
        m[i].y = (WORD)(sys_rand() % (256 - BH));
        m[i].dx = (WORD)((i & 1) ? 2 : -1);
        m[i].dy = (WORD)((i & 2) ? 1 : -2);
        m[i].oldx[0] = m[i].oldx[1] = -1;
    }

    while (!key_hit(KEY_ESC) && !joy_quit() && !mouse_left()) {
        Bitmap *back = &buf[cur];

        /* 1. erase where this buffer drew bobs two frames ago */
        for (i = 0; i < NBOBS; i++)
            if (m[i].oldx[cur] >= 0)
                blit_restore(&bg, back, &bobs[0], m[i].oldx[cur], m[i].oldy[cur]);

        /* 2. move and draw */
        for (i = 0; i < NBOBS; i++) {
            m[i].x = (WORD)(m[i].x + m[i].dx);
            m[i].y = (WORD)(m[i].y + m[i].dy);
            if (m[i].x < 0 || m[i].x > 320 - BW - 16) { m[i].dx = (WORD)-m[i].dx; m[i].x = (WORD)(m[i].x + m[i].dx); }
            if (m[i].y < 0 || m[i].y > 256 - BH)      { m[i].dy = (WORD)-m[i].dy; m[i].y = (WORD)(m[i].y + m[i].dy); }
            blit_bob(back, &bobs[i & 3], m[i].x, m[i].y);
            m[i].oldx[cur] = m[i].x;
            m[i].oldy[cur] = m[i].y;
        }
        blit_wait();

        /* 3. queue it for display; after the next vertical blank it is on
              screen and the other buffer is free to draw into */
        display_show(back, 0, 0);
        sys_wait_vbl();
        cur ^= 1;
    }

    sys_exit();
    return 0;
}
