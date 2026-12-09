/*
 * music_cave.h - "Beneath the Embers": Ember Caverns' soundtrack.
 *
 * Mysterious, and a tad scary. 12 bars of 4/4 at 50 BPM, 57.6 s (52920 samples a beat), in D minor with the dark
 * notes kept: the flat second (Eb over the D that never leaves), the flat fifth (Ab) and the dominant's flat ninth.
 * Under everything a drone on D, built from sines of a whole number of cycles in the loop, so it swells and sinks
 * without a seam. Over it a slow pad of cold chords, a glass music box that plays a sparse four-note figure
 * (A, Ab, F; Eb falling to D; the Ab alone) and answers itself in echoes, drops of water a long way off, a heartbeat
 * that comes in for the second third, a rumble that swells like something turning over in the dark, a metal clang far
 * off and a cluster of high ghostly voices on the three tensest chords. Nothing is hurried and nothing resolves:
 * the last chord (Dm7b5) falls back to the Dm that begins the loop.
 * Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_CAVE_H
#define BERNIE_MUSIC_CAVE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_CAVE_BPM 50
#define MUSIC_CAVE_BEATS_PER_BAR 4
#define MUSIC_CAVE_BARS 12
#define MUSIC_CAVE_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_CAVE_BPM)
#define MUSIC_CAVE_FRAMES (MUSIC_CAVE_SAMPLES_PER_BEAT * MUSIC_CAVE_BEATS_PER_BAR * MUSIC_CAVE_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_CAVE_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_cave_render(Music *out);

#endif /* BERNIE_MUSIC_CAVE_H */
