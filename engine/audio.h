/* audio.h - sound effects on Paula's 4 channels (8-bit signed samples) */
#ifndef AUDIO_H
#define AUDIO_H
#include "hw.h"

/* PAL period for a sample rate: 3546895 / rate. e.g. 8000 Hz -> 443 */
#define AUDIO_PERIOD(hz) ((UWORD)(3546895UL / (hz)))

/* Play a sample once on channel ch (0-3). sample must be in chip RAM,
   len in WORDS (bytes / 2), volume 0-64. */
void sfx_play(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume);
/* Same, but loops until sfx_stop(). */
void sfx_loop(UBYTE ch, const BYTE *sample, UWORD len_words,
              UWORD period, UBYTE volume);
void sfx_stop(UBYTE ch);
void sfx_volume(UBYTE ch, UBYTE volume);
#endif
