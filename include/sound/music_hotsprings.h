/*
 * music_hotsprings.h - The Hot Springs' two soundtracks (the spec: "a relaxed, bubbly marimba chiptune with a gentle bass, which turns bouncier and more urgent in the geyser field and the misty cliffs").
 *
 * "Lantern Bath" is the relaxed one (the trail, the terraces, the cave spring and the lookout): G major pentatonic, 16 bars of 4/4 at 112 BPM (34.3 s): a marimba tune with a second marimba
 * rippling under it, a soft round bass, bubbles rising out of the water, a shaker and a wood block. "Rolling Boil" is the urgent one (the geyser field and the cliffs): E minor at 140 BPM
 * (16 bars, 27.4 s): the marimbas in driving eighths, a bouncing octave bass, a kick on 1 and 3, the block cracking on 2 and 4 and the water boiling over. Each comes back to the bar it starts
 * on, so both are seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_HOTSPRINGS_H
#define BERNIE_MUSIC_HOTSPRINGS_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_HOTSPRINGS_BPM 112
#define MUSIC_HOTSPRINGS_BOIL_BPM 140
#define MUSIC_HOTSPRINGS_BARS 16
#define MUSIC_HOTSPRINGS_BEATS_PER_BAR 4
#define MUSIC_HOTSPRINGS_FRAMES (MUSIC_RATE * 60 / MUSIC_HOTSPRINGS_BPM * MUSIC_HOTSPRINGS_BEATS_PER_BAR * MUSIC_HOTSPRINGS_BARS)
#define MUSIC_HOTSPRINGS_BOIL_FRAMES (MUSIC_RATE * 60 / MUSIC_HOTSPRINGS_BOIL_BPM * MUSIC_HOTSPRINGS_BEATS_PER_BAR * MUSIC_HOTSPRINGS_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_HOTSPRINGS_BPM == 0, "a beat must be a whole number of samples");
_Static_assert(MUSIC_RATE * 60 % MUSIC_HOTSPRINGS_BOIL_BPM == 0, "a beat must be a whole number of samples");

/* Render the loops into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_hotsprings_render(Music *out);
bool music_hotsprings_boil_render(Music *out);

#endif /* BERNIE_MUSIC_HOTSPRINGS_H */
