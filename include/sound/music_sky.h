/*
 * music_sky.h - "Afterburner": Aurora Ridge's soundtrack.
 *
 * Upbeat rock with a Top Gun feel (the user, 2026-12-10: "more upbeat, rock style, very much Top Gun vibes"), an original tune: 16 bars of 4/4
 * at 140 BPM, about 27 s (18900 samples a beat), in E minor. Two overdriven guitars, double-tracked left and right, chug palm-muted eighth
 * notes and open out into ringing power chords in the chorus; a picked bass drives under them; a bright lead synth sings a heroic, soaring
 * hook (rising fourths, then long held notes); a kick, snare backbeat, running hi-hats, crashes on the downbeats of the sections and a
 * tom fill that leads round the loop; a string pad glues it. The verses sit on Em, Em, C, D; the chorus on C, G, D, Em; and it ends on D,
 * the flat seven, which falls back into the E minor that begins it. It opens at full band: the loop starts on a crash. Seamless as
 * music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_SKY_H
#define BERNIE_MUSIC_SKY_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_SKY_BPM 140
#define MUSIC_SKY_BEATS_PER_BAR 4
#define MUSIC_SKY_BARS 16
#define MUSIC_SKY_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_SKY_BPM)
#define MUSIC_SKY_FRAMES (MUSIC_SKY_SAMPLES_PER_BEAT * MUSIC_SKY_BEATS_PER_BAR * MUSIC_SKY_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_SKY_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_sky_render(Music *out);

#endif /* BERNIE_MUSIC_SKY_H */
