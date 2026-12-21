/*
 * music_stables.[ch] - "Hay and Lanterns": the Reindeer Stables' soundtrack: the score alone: a warm, folksy barn-dance jig on a bowed fiddle over a plucked oom-pah bass, strummed guitar and sleigh bells.
 * It plays the score of music_stables_score.h; the same length as its twin, so music_track_for_game can pass from one to the other while the loop goes on.
 */
#ifndef BERNIE_MUSIC_STABLES_H
#define BERNIE_MUSIC_STABLES_H

#include <stdbool.h>

#include "sound/music.h"

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_stables_render(Music *out);

#endif /* BERNIE_MUSIC_STABLES_H */
