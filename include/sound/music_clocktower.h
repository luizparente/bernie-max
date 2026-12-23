/*
 * music_clocktower.h - The Clocktower's two soundtracks (the user's brief: a mechanical waltz in three-four time with a ticking percussion line and a music-box melody, tightening into a faster, more
 * frantic pulse as the gears speed up toward the bell chamber).
 *
 * "Midnight Waltz" plays through the tower: E minor, 24 bars of 3/4 at 144 BPM (30 s): a music-box melody over an oom-pah-pah of plucked bass and soft chords, a tick and a tock on the beats,
 * a gear's clunk every other bar and a thin pad. "Racing Hands" is the same score in the Bell Chamber (game_in_bell_chamber) at 180 BPM (24 s): the ticking in eighths, a drum on every bar,
 * the bass on every beat, the tune doubled an octave up and a great bell tolling under each phrase. Each is seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_CLOCKTOWER_H
#define BERNIE_MUSIC_CLOCKTOWER_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_CLOCKTOWER_BPM 144
#define MUSIC_CLOCKTOWER_BELL_BPM 180
#define MUSIC_CLOCKTOWER_BARS 24
#define MUSIC_CLOCKTOWER_BEATS_PER_BAR 3
#define MUSIC_CLOCKTOWER_FRAMES (MUSIC_RATE * 60 / MUSIC_CLOCKTOWER_BPM * MUSIC_CLOCKTOWER_BEATS_PER_BAR * MUSIC_CLOCKTOWER_BARS)
#define MUSIC_CLOCKTOWER_BELL_FRAMES (MUSIC_RATE * 60 / MUSIC_CLOCKTOWER_BELL_BPM * MUSIC_CLOCKTOWER_BEATS_PER_BAR * MUSIC_CLOCKTOWER_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_CLOCKTOWER_BPM == 0, "a beat must be a whole number of samples");
_Static_assert(MUSIC_RATE * 60 % MUSIC_CLOCKTOWER_BELL_BPM == 0, "a beat must be a whole number of samples");

/* Render the loops into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_clocktower_render(Music *out);
bool music_clocktower_bell_render(Music *out);

#endif /* BERNIE_MUSIC_CLOCKTOWER_H */
