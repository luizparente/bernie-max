/*
 * music_crypt.[ch] - The two soundtracks under the palace.
 *
 * "Secret Catacombs": D minor, 16 bars of 4/4 at 72 BPM: a low drone, a slow heartbeat, drops of harp far off and a bell that tolls every fourth bar. Quiet and uneasy, with room to hear the dark.
 * "The Witch's Fury": E minor, 16 bars of 4/4 at 168 BPM: a bass that will not stop, stabbing chords, a sharp tune that leans on the flat second, timpani. No SDL.
 */
#ifndef BERNIE_MUSIC_CRYPT_H
#define BERNIE_MUSIC_CRYPT_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_CRYPT_BARS 16
#define MUSIC_CATACOMBS_BPM 72
#define MUSIC_WITCH_BPM 168
#define MUSIC_CATACOMBS_FRAMES (MUSIC_RATE * 60 / MUSIC_CATACOMBS_BPM * 4 * MUSIC_CRYPT_BARS)
#define MUSIC_WITCH_FRAMES (MUSIC_RATE * 60 / MUSIC_WITCH_BPM * 4 * MUSIC_CRYPT_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_CATACOMBS_BPM == 0, "a beat must be a whole number of samples");
_Static_assert(MUSIC_RATE * 60 % MUSIC_WITCH_BPM == 0, "a beat must be a whole number of samples");

/* Render the loops into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_catacombs_render(Music *out);
bool music_witch_render(Music *out);

#endif /* BERNIE_MUSIC_CRYPT_H */
