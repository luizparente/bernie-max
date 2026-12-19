/*
 * music_mine_score.[ch] - The one score of Abandoned Mine's three tracks: "Deep Quiet" (music_mine.h) is it alone, "Runaway" (music_mine_rail.h) adds the rattling rhythm of the cart, and "Lamplight"
 * (music_mine_warm.h) adds the warmer melodic line that joins once the Miner's Torch is found (the brief: "sparse and tense... a warmer melodic line joins after the torch").
 *
 * E minor, 8 bars of 4/4 at 60 BPM, 32 s (a beat is exactly one second of samples). Sparse and tense: a low drone on E and B (sines of a whole number of cycles in the loop) that swells and sinks, a low
 * plodding thud on the first and third beats, drips (small silver plinks at uneven places), a slow scrape of noise in bars 3 and 7 and a pad of cold chords (Em, C, Am, B) a long way off. The cart's
 * version adds a dry rattle on the eighths and a knocking pattern of rail joints; the warm one a soft woody voice playing a slow melody in the pad's chords. All open at full weight. Seamless as music.h
 * explains. No SDL.
 */
#ifndef BERNIE_MUSIC_MINE_SCORE_H
#define BERNIE_MUSIC_MINE_SCORE_H

#include <stdbool.h>

#include "sound/music.h"

#define MUSIC_MINE_BPM 60
#define MUSIC_MINE_BEATS_PER_BAR 4
#define MUSIC_MINE_BARS 8
#define MUSIC_MINE_SAMPLES_PER_BEAT (MUSIC_RATE * 60 / MUSIC_MINE_BPM)
#define MUSIC_MINE_FRAMES (MUSIC_MINE_SAMPLES_PER_BEAT * MUSIC_MINE_BEATS_PER_BAR * MUSIC_MINE_BARS)

_Static_assert(MUSIC_RATE * 60 % MUSIC_MINE_BPM == 0, "a beat must be a whole number of samples");

typedef enum MineScore {
    MINE_SCORE_DEEP,        /* the tunnels, the cavern, the shaft */
    MINE_SCORE_RAIL,        /* the Rail Run */
    MINE_SCORE_WARM         /* once he has the torch */
} MineScore;

/* Renders the score's `version` into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_mine_score_render(Music *out, MineScore version);

#endif /* BERNIE_MUSIC_MINE_SCORE_H */
