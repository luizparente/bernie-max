/*
 * music_pass_roll.[ch] - "Avalanche": Blizzard Pass's soundtrack while a giant snowball is coming or rolling: the same score with the beat building under it.
 * It plays the score of music_pass_score.h with its beat; the same length as its calm twin, so music_track_for_game can pass from one to the other while the loop goes on.
 */
#ifndef BERNIE_MUSIC_PASS_ROLL_H
#define BERNIE_MUSIC_PASS_ROLL_H

#include <stdbool.h>

#include "sound/music.h"

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_pass_roll_render(Music *out);

#endif /* BERNIE_MUSIC_PASS_ROLL_H */
