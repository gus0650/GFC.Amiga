#include "aga.h"
#include "copper.h"
#include "sys.h"

#define DENISEID 0x07c
#define BPLCON3  0x106
#define BPLCON4  0x10c
#define FMODE    0x1fc

#define CON3_NORMAL 0x0c00       /* playfield 2 uses the colours from 8 on */
#define CON3_LOW    0x0e00       /* colour writes set the low 4 bits */

/* A sprite starts with 2 x 8 bytes of position, then every line has 8 bytes
   per plane, like an interleaved bitmap. It ends with 2 x 8 bytes of 0. */
#define SPR_HEAD 8               /* in words */
#define SPR_LINE 8

static __chip UWORD spr_empty[SPR_HEAD + 3];   /* + 3: it must start at a multiple of 8 bytes */

BOOL aga_present(void)
{
    return (REGW(DENISEID) & 0xff) == 0xf8;
}

void aga_init(void)
{
    REGW(FMODE)   = 0x000c;      /* sprites 64 pixels wide, bitplanes as on OCS */
    REGW(BPLCON3) = CON3_NORMAL;
    REGW(BPLCON4) = 0x0011;      /* sprites use the colours from 16 on */
}

void aga_cop_colors(UWORD first, const ULONG *rgb, UWORD count)
{
    UWORD i;

    /* The high 4 bits of red, green and blue first, that also sets the low ones */
    for (i = 0; i < count; i++)
        cop_move((UWORD)(COLOR00 + (first + i) * 2),
                 (UWORD)(((rgb[i] >> 12) & 0xf00) | ((rgb[i] >> 8) & 0x0f0) | ((rgb[i] >> 4) & 0x00f)));
    cop_move(BPLCON3, CON3_LOW);
    for (i = 0; i < count; i++)
        cop_move((UWORD)(COLOR00 + (first + i) * 2),
                 (UWORD)(((rgb[i] >> 8) & 0xf00) | ((rgb[i] >> 4) & 0x0f0) | (rgb[i] & 0x00f)));
    cop_move(BPLCON3, CON3_NORMAL);
}

BOOL aga_spr_init(AgaSprite *s, UWORD h)
{
    s->data = (UWORD *)sys_alloc_chip((2 * SPR_HEAD + (ULONG)h * SPR_LINE) * 2);
    if (!s->data) return 0;
    bm_init(&s->bm, s->data + SPR_HEAD, 64, h, 2);
    return 1;
}

void aga_spr_pos(AgaSprite *s, WORD x, WORD y)
{
    UWORD hstart = (UWORD)(x + 128), vstart = (UWORD)(y + 0x2c);
    UWORD vstop = (UWORD)(vstart + s->bm.h);

    s->data[0] = (UWORD)((vstart << 8) | ((hstart >> 1) & 0xff));
    s->data[4] = (UWORD)((vstop << 8) | ((vstart >> 6) & 4) | ((vstop >> 7) & 2) | (hstart & 1));
}

void aga_spr_show(UWORD channel, const AgaSprite *s)
{
    display_set_sprite_ptr(channel, s ? s->data : (UWORD *)(((ULONG)spr_empty + 7) & ~7UL));
}

void aga_spr_clear(void)
{
    UWORD i;
    for (i = 0; i < 8; i++) aga_spr_show(i, NULL);
}
