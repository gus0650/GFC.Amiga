#include "audio.h"

#define AUD_LC(c)  (0x0a0 + (c) * 0x10)
#define AUD_LEN(c) (0x0a4 + (c) * 0x10)
#define AUD_PER(c) (0x0a6 + (c) * 0x10)
#define AUD_VOL(c) (0x0a8 + (c) * 0x10)

static __chip BYTE silence[4];

static void aud_wait_lines(UWORD n)
{
    UBYTE v = (UBYTE)(REGW(VHPOSR) >> 8);
    while (n) {
        UBYTE nv = (UBYTE)(REGW(VHPOSR) >> 8);
        if (nv != v) { v = nv; n--; }
    }
}

static UWORD aud_period[4];      /* of the last sound on each channel */

/* Start sample; after Paula has latched it, queue next/next_len (NULL = loop it).
   Paula stops only after the two samples it is playing, that is two periods of
   the old sound (a raster line has 227 clocks). With DMA on again before that,
   the old sound goes on and the new one gets lost. Then Paula needs up to two
   lines to fetch the start address. */
static void aud_start(UBYTE ch, const BYTE *sample, UWORD len, UWORD period,
                      UBYTE volume, const BYTE *next, UWORD next_len)
{
    ch &= 3;
    REGW(DMACON) = (UWORD)(1 << ch);          /* stop channel */
    aud_wait_lines((UWORD)(aud_period[ch] / 113 + 2));
    aud_period[ch] = period;
    REGL(AUD_LC(ch))  = (ULONG)sample;
    REGW(AUD_LEN(ch)) = len;
    REGW(AUD_PER(ch)) = period;
    REGW(AUD_VOL(ch)) = volume;
    REGW(DMACON) = (UWORD)(DMAF_SETCLR | (1 << ch));
    if (next) {
        aud_wait_lines(3);
        REGL(AUD_LC(ch))  = (ULONG)next;
        REGW(AUD_LEN(ch)) = next_len;
    }
}

void sfx_play(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume)
{
    aud_start(ch, sample, len_words, period, volume, silence, 1);
}

void sfx_loop(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume)
{
    aud_start(ch, sample, len_words, period, volume, NULL, 0);
}

void sfx_stop(UBYTE ch)
{
    ch &= 3;
    REGW(DMACON) = (UWORD)(1 << ch);
    REGW(AUD_VOL(ch)) = 0;
}

void sfx_volume(UBYTE ch, UBYTE volume) { REGW(AUD_VOL(ch & 3)) = volume; }

void sound_play(UBYTE ch, const Sound *s)
{
    if (s && s->data && s->len)
        aud_start(ch, s->data, s->len, s->period, s->volume, silence, 1);
}

void sound_loop(UBYTE ch, const Sound *s)
{
    if (!s || !s->data || !s->len) return;
    if (s->loop_len)
        aud_start(ch, s->data, s->len, s->period, s->volume,
                   s->data + (ULONG)s->loop_start * 2, s->loop_len);
    else
        aud_start(ch, s->data, s->len, s->period, s->volume, NULL, 0);
}
