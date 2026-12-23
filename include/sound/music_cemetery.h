/*
 * music_cemetery.[ch] - The two soundtracks among the graves.
 *
 * "Cold Cemetery": B minor, 16 bars of 4/4 at 84 BPM: a lonely music-box tune over slow cold chords, wind in the strings, a tolling bell.
 * "The Last Stand": C minor, 32 bars of 4/4 at 180 BPM: the Witch's last fight - galloping bass, timpani, a brave tune that the two answer back with, climbing through the second half. No SDL.
 */
#ifndef BERNIE_MUSIC_CEMETERY_H
#define BERNIE_MUSIC_CEMETERY_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_CEMETERY_BPM 84
#define MUSIC_CEMETERY_BARS 16
#define MUSIC_SHOWDOWN_BPM 180
#define MUSIC_SHOWDOWN_BARS 32
#define MUSIC_CEMETERY_FRAMES (MUSIC_RATE * 60 / MUSIC_CEMETERY_BPM * 4 * MUSIC_CEMETERY_BARS)
#define MUSIC_SHOWDOWN_FRAMES (MUSIC_RATE * 60 / MUSIC_SHOWDOWN_BPM * 4 * MUSIC_SHOWDOWN_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_CEMETERY_BPM == 0, "a beat must be a whole number of samples");
_Static_assert(MUSIC_RATE * 60 % MUSIC_SHOWDOWN_BPM == 0, "a beat must be a whole number of samples");

/* Render the loops into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_cemetery_render(Music *out);
bool music_showdown_render(Music *out);

#endif /* BERNIE_MUSIC_CEMETERY_H */
