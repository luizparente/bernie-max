/*
 * music_boiler.[ch] - "Boiler Room": the Elf Workshop's boiler hall, the hottest and loudest part.
 *
 * The workshop's tune gone industrial: C minor, 16 bars of 4/4 at 140 BPM, about 27.4 s (18900 samples a beat). A sub bass leans on the beat and an
 * overdriven chug rides the eighths; a kick pounds all four beats, a snare cracks on the second and fourth, hats tick on the eighths and metal clanks and an anvil
 * ring on the off-beats with a gust of steam; a driving guitar riff plays the carol's shape in the minor (C minor, A flat, B flat, F minor and G minor).
 * Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_BOILER_H
#define BERNIE_MUSIC_BOILER_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_BOILER_BPM 140
#define MUSIC_BOILER_BEATS_PER_BAR 4
#define MUSIC_BOILER_BARS 16
#define MUSIC_BOILER_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_BOILER_BPM)
#define MUSIC_BOILER_FRAMES (MUSIC_BOILER_SAMPLES_PER_BEAT * MUSIC_BOILER_BEATS_PER_BAR * MUSIC_BOILER_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_BOILER_BPM == 0, "a beat must be a whole number of samples");

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_boiler_render(Music *out);

#endif /* BERNIE_MUSIC_BOILER_H */
