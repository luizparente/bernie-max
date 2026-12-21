/*
 * music_falls.h - Arctic Falls' two soundtracks (the user's brief, 2026-12-20: "a wide, sweeping chiptune with shimmering arpeggios and a steady drumbeat under the roar of water; urgent in the rapids").
 *
 * "Cascade" is the calm one for the shelf, the camp and the climb: A major, 16 bars of 4/4 at 120 BPM (32 s), wide and bright: a square-wave lead singing long notes over rippling arpeggios that
 * shimmer across the stereo field, a steady kick and a soft snare, a bass on the roots, a pad, and a bed of water noise that rises and falls like the falls themselves.
 * "Rapids" is the urgent one for the head of the falls (game_in_rapids): the same key turned to F# minor and the tempo up to 150 BPM (16 bars, 25.6 s): driving eighth-note arpeggios, a four-on-the-floor
 * kick with a snare on 2 and 4, a pounding bass, a hard lead and a louder roar of water. Each is seamless as music.h explains: both come back to the bar they start on. No SDL.
 */
#ifndef BERNIE_MUSIC_FALLS_H
#define BERNIE_MUSIC_FALLS_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_FALLS_BPM 120
#define MUSIC_FALLS_RAPIDS_BPM 150
#define MUSIC_FALLS_BARS 16
#define MUSIC_FALLS_BEATS_PER_BAR 4
#define MUSIC_FALLS_FRAMES (MUSIC_RATE * 60 / MUSIC_FALLS_BPM * MUSIC_FALLS_BEATS_PER_BAR * MUSIC_FALLS_BARS)
#define MUSIC_FALLS_RAPIDS_FRAMES (MUSIC_RATE * 60 / MUSIC_FALLS_RAPIDS_BPM * MUSIC_FALLS_BEATS_PER_BAR * MUSIC_FALLS_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_FALLS_BPM == 0, "a beat must be a whole number of samples");
_Static_assert(MUSIC_RATE * 60 % MUSIC_FALLS_RAPIDS_BPM == 0, "a beat must be a whole number of samples");

/* Render the loops into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_falls_render(Music *out);
bool music_falls_rapids_render(Music *out);

#endif /* BERNIE_MUSIC_FALLS_H */
