/*
 * music_mine_rail.[ch] - "Runaway": Abandoned Mine's soundtrack for the Rail Run: the same score with the cart's rattle and the knock of rail joints. It plays the score of music_mine_score.h; the same length as its twins, so music_track_for_game can pass from one to the other while the loop goes on.
 */
#ifndef BERNIE_MUSIC_MINE_RAIL_H
#define BERNIE_MUSIC_MINE_RAIL_H

#include <stdbool.h>

#include "sound/music.h"

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_mine_rail_render(Music *out);

#endif /* BERNIE_MUSIC_MINE_RAIL_H */
