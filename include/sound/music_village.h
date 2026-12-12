/*
 * music_village.h - "Sugar Plum Sleigh": Gingerbread Village's soundtrack.
 *
 * Jaunty and warm, a sleigh ride through a candy hamlet, in G major: 16 bars of 4/4 at 120 BPM, about 32 s (22050 samples a beat at 44.1 kHz). A glockenspiel
 * hops through a bouncy tune with a twinkling echo; a pizzicato bass plays the "oom" on the first and third beats and a plucked chord answers with
 * the "pah" on the second and fourth; sleigh bells jingle on every eighth with a tuned ring on the bar, and a wood block ticks the back beat. It
 * builds through the loop and comes back to G from the dominant (D), so it never ends, it only starts again. Seamless as music.h explains.
 * The foundry has its own tune (music_foundry.h). No SDL.
 */
#ifndef BERNIE_MUSIC_VILLAGE_H
#define BERNIE_MUSIC_VILLAGE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_VILLAGE_BPM 120
#define MUSIC_VILLAGE_BEATS_PER_BAR 4
#define MUSIC_VILLAGE_BARS 16
#define MUSIC_VILLAGE_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_VILLAGE_BPM)
#define MUSIC_VILLAGE_FRAMES (MUSIC_VILLAGE_SAMPLES_PER_BEAT * MUSIC_VILLAGE_BEATS_PER_BAR * MUSIC_VILLAGE_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_VILLAGE_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_village_render(Music *out);

#endif /* BERNIE_MUSIC_VILLAGE_H */
