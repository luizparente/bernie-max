/*
 * music_house.h - "Sunday Morning": the house's soundtrack.
 *
 * Calm and warm, in G major (the user, 2026-12-09: nothing sad or melancholic, no minor key): 16 bars of 4/4 at
 * 80 BPM, 48 s (33075 samples a beat). A kalimba sings a slow, stepwise tune with a soft echo a dotted beat behind
 * it; a felt piano rocks gentle broken chords; a round bass and a warm pad hold the chords; a brush keeps the time and
 * a frame drum breathes on the downbeat. The harmony only moves between major chords (G, D, C and the ii and
 * the sus of the cadence), the B part leans into C (the subdominant: the sunny side), and the loop comes back to G
 * through D (a dominant resolving) so it never ends, it only starts again.
 * Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_HOUSE_H
#define BERNIE_MUSIC_HOUSE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_HOUSE_BPM 80
#define MUSIC_HOUSE_BEATS_PER_BAR 4
#define MUSIC_HOUSE_BARS 16
#define MUSIC_HOUSE_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_HOUSE_BPM)
#define MUSIC_HOUSE_FRAMES (MUSIC_HOUSE_SAMPLES_PER_BEAT * MUSIC_HOUSE_BEATS_PER_BAR * MUSIC_HOUSE_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_HOUSE_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_house_render(Music *out);

#endif /* BERNIE_MUSIC_HOUSE_H */
