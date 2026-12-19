/*
 * music_wreck.[ch] - "Frozen Shanty": the Icebound Wreck's soundtrack: the score alone: a stately minor sea shanty on a reedy accordion over creaking strings, a swaying bass and a tolling bell.
 * It plays the score of music_wreck_score.h; the same length as its twin, so music_track_for_game can pass from one to the other while the loop goes on.
 */
#ifndef BERNIE_MUSIC_WRECK_H
#define BERNIE_MUSIC_WRECK_H

#include <stdbool.h>

#include "sound/music.h"

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_wreck_render(Music *out);

#endif /* BERNIE_MUSIC_WRECK_H */
