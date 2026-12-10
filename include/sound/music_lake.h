/*
 * music_lake.h - "Glimmer": Glimmer Lake's soundtrack.
 *
 * Bright and sparkling, a clear blue day on the ice, in D major: 16 bars of 4/4 at 112 BPM, about 34 s (23625 samples a beat). A glockenspiel
 * sings an airy, leaping tune with a twinkling echo; a harp-like pluck runs rippling broken chords across the stereo field like light on the
 * ice; a pizzicato bass and a pad hold D, A, B minor and G; a soft kick breathes on the beat and shakers skate along the off-beats (the slide
 * of the ice). It builds through the loop and comes back to D from the dominant (A), so it never ends, it only starts again.
 * Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_LAKE_H
#define BERNIE_MUSIC_LAKE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_LAKE_BPM 112
#define MUSIC_LAKE_BEATS_PER_BAR 4
#define MUSIC_LAKE_BARS 16
#define MUSIC_LAKE_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_LAKE_BPM)
#define MUSIC_LAKE_FRAMES (MUSIC_LAKE_SAMPLES_PER_BEAT * MUSIC_LAKE_BEATS_PER_BAR * MUSIC_LAKE_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_LAKE_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_lake_render(Music *out);

#endif /* BERNIE_MUSIC_LAKE_H */
