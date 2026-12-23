/*
 * music_halls.h - The Snow Queen's Halls' two soundtracks (the user's brief: "a grand, haunting waltz with harpsichord leads, glassy bell tones and a slow, elegant bassline. It turns darker and more
 * dramatic as the palace climbs toward the throne room").
 *
 * "Waltz of Mirrors": G minor, 32 bars of 3/4 at 144 BPM (40 s): a harpsichord sings the tune over its own soft "pah, pah" on the second and third beats, a slow bass on each downbeat, a pad, and
 * glass bells that answer. "The Queen's Throne" (the Crystal Atrium and the doors) is the same score a shade faster (150 BPM, 38.4 s) and darker: the harpsichord doubled an octave below, a low pedal
 * under the chords, shivering high strings, timpani on the downbeats with a roll at the end of each phrase, a tolling bell, in a bigger room. Each is seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_HALLS_H
#define BERNIE_MUSIC_HALLS_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_HALLS_BPM 144
#define MUSIC_THRONE_BPM 150
#define MUSIC_HALLS_BARS 32
#define MUSIC_HALLS_BEATS_PER_BAR 3
#define MUSIC_HALLS_FRAMES (MUSIC_RATE * 60 / MUSIC_HALLS_BPM * MUSIC_HALLS_BEATS_PER_BAR * MUSIC_HALLS_BARS)
#define MUSIC_THRONE_FRAMES (MUSIC_RATE * 60 / MUSIC_THRONE_BPM * MUSIC_HALLS_BEATS_PER_BAR * MUSIC_HALLS_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_HALLS_BPM == 0, "a beat must be a whole number of samples");
_Static_assert(MUSIC_RATE * 60 % MUSIC_THRONE_BPM == 0, "a beat must be a whole number of samples");

/* Render the loops into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_halls_render(Music *out);
bool music_throne_render(Music *out);

#endif /* BERNIE_MUSIC_HALLS_H */
