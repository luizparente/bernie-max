/*
 * music_pass.[ch] - "Moonlit Pass": Blizzard Pass's soundtrack: the score alone: a low wind drone, a slow minor melody on a silver bell and a far-off tolling.
 * It plays the score of music_pass_score.h; the same length as its rolling twin, so music_track_for_game can pass from one to the other while the loop goes on.
 */
#ifndef BERNIE_MUSIC_PASS_H
#define BERNIE_MUSIC_PASS_H

#include <stdbool.h>

#include "sound/music.h"

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_pass_render(Music *out);

#endif /* BERNIE_MUSIC_PASS_H */
