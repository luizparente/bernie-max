/*
 * music_sleigh.[ch] - The two soundtracks of the way home.
 *
 * "Sleigh Ride Home": F major, 32 bars of 4/4 at 150 BPM: sleigh bells on every eighth, an oom-pah bass, a skipping celesta tune with the bells answering. From Santa's arrival to the last present.
 * "To My Dear Ones": C major, 16 bars of 4/4 at 72 BPM: a slow, warm lullaby on celesta and harp, for "The End" and the dedication. No SDL.
 */
#ifndef BERNIE_MUSIC_SLEIGH_H
#define BERNIE_MUSIC_SLEIGH_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_SLEIGH_BPM 150
#define MUSIC_SLEIGH_BARS 32
#define MUSIC_THE_END_BPM 72
#define MUSIC_THE_END_BARS 16
#define MUSIC_SLEIGH_FRAMES (MUSIC_RATE * 60 / MUSIC_SLEIGH_BPM * 4 * MUSIC_SLEIGH_BARS)
#define MUSIC_THE_END_FRAMES (MUSIC_RATE * 60 / MUSIC_THE_END_BPM * 4 * MUSIC_THE_END_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_SLEIGH_BPM == 0, "a beat must be a whole number of samples");
_Static_assert(MUSIC_RATE * 60 % MUSIC_THE_END_BPM == 0, "a beat must be a whole number of samples");

/* Render the loops into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_sleigh_render(Music *out);
bool music_the_end_render(Music *out);

#endif /* BERNIE_MUSIC_SLEIGH_H */
