/*
 * music_mine_warm.[ch] - "Lamplight": Abandoned Mine's soundtrack for once the Miner's Torch is found: the same score with a warmer, woody melodic line. It plays the score of music_mine_score.h; the same length as its twins, so music_track_for_game can pass from one to the other while the loop goes on.
 */
#ifndef BERNIE_MUSIC_MINE_WARM_H
#define BERNIE_MUSIC_MINE_WARM_H

#include <stdbool.h>

#include "sound/music.h"

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_mine_warm_render(Music *out);

#endif /* BERNIE_MUSIC_MINE_WARM_H */
