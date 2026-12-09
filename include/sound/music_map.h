/*
 * music_map.h - "Over the Snowfields": the world map's soundtrack.
 *
 * The overworld theme: bright, bouncy and adventurous, in D major. 24 bars of 4/4 at 100 BPM, 57.6 s (26460 samples a
 * beat), in three eights: the tune on a marimba over a plucked bass and backbeat chords (A), the same tune
 * a step higher with a pad, a bell counter-line, a snare and shakers (B), and the first tune again with the bells
 * doubling it an octave up (A). The last bar of every eight is a drum fill that tips into the next. The harmony keeps
 * to D, G, A and the relative minor passing through (Bm, Em) so it travels without ever turning sad, and every eight
 * ends on A7, the dominant, so the loop leaps back to D with nothing in between.
 * Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_MAP_H
#define BERNIE_MUSIC_MAP_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_MAP_BPM 100
#define MUSIC_MAP_BEATS_PER_BAR 4
#define MUSIC_MAP_BARS 24
#define MUSIC_MAP_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_MAP_BPM)
#define MUSIC_MAP_FRAMES (MUSIC_MAP_SAMPLES_PER_BEAT * MUSIC_MAP_BEATS_PER_BAR * MUSIC_MAP_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_MAP_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_map_render(Music *out);

#endif /* BERNIE_MUSIC_MAP_H */
