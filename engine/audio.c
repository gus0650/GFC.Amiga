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

static void aud_start(UBYTE ch, const BYTE *sample, UWORD len, UWORD period,
                  UBYTE volume, BOOL loop)
{
    ch &= 3;
    REGW(DMACON) = (UWORD)(1 << ch);          /* stop channel */
    aud_wait_lines(2);
    REGL(AUD_LC(ch))  = (ULONG)sample;
    REGW(AUD_LEN(ch)) = len;
    REGW(AUD_PER(ch)) = period;
    REGW(AUD_VOL(ch)) = volume;
    REGW(DMACON) = (UWORD)(DMAF_SETCLR | (1 << ch));
    if (!loop) {
        /* Paula has latched the sample; queue silence to play after it */
        aud_wait_lines(2);
        REGL(AUD_LC(ch))  = (ULONG)silence;
        REGW(AUD_LEN(ch)) = 1;
    }
}

void sfx_play(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume)
{
    aud_start(ch, sample, len_words, period, volume, 0);
}

void sfx_loop(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume)
{
    aud_start(ch, sample, len_words, period, volume, 1);
}

void sfx_stop(UBYTE ch)
{
    ch &= 3;
    REGW(DMACON) = (UWORD)(1 << ch);
    REGW(AUD_VOL(ch)) = 0;
}

void sfx_volume(UBYTE ch, UBYTE volume) { REGW(AUD_VOL(ch & 3)) = volume; }
