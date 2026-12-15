/*
 * music_pass_score.[ch] - The one score of Blizzard Pass's two tracks: "Moonlit Pass" (music_pass.h) is it alone, and "Avalanche" (music_pass_roll.h) is the same score with a beat
 * under it, which is what the user asked for ("the beat builds only when snowballs roll").
 *
 * B minor, 12 bars of 4/4 at 54 BPM, about 53.3 s (49000 samples a beat). Sparse and haunting: a low drone on B and F sharp that swells and sinks with the wind (sines of a whole number
 * of cycles in the loop), a slow pad of cold chords (Bm, G, Em, F#m, D, A), a bell-like glass voice that plays a slow melody of half and whole notes with long echoes, a few long
 * gusts of noise (the wind) and, far off, a low bell that tolls. The rolling version adds a muffled timpani on every beat with a second drum on the off-beats, a dry rattle of bone on the
 * eighths and a rumble that does not stop. Both open with the drone, the pad and the first melody note at full weight. Seamless as music.h explains. No SDL.
 */
#ifndef BERNIE_MUSIC_PASS_SCORE_H
#define BERNIE_MUSIC_PASS_SCORE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_PASS_BPM 54
#define MUSIC_PASS_BEATS_PER_BAR 4
#define MUSIC_PASS_BARS 12
#define MUSIC_PASS_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_PASS_BPM)
#define MUSIC_PASS_FRAMES (MUSIC_PASS_SAMPLES_PER_BEAT * MUSIC_PASS_BEATS_PER_BAR * MUSIC_PASS_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_PASS_BPM == 0, "a beat must be a whole number of samples");

/* Renders the score (with its beat when `rolling`) into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_pass_score_render(Music *out, bool rolling);

#endif /* BERNIE_MUSIC_PASS_SCORE_H */
