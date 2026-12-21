/*
 * music_stables_tense.[ch] - "Hayloft Gallop": the same score with a driving beat under it (a kick on every beat, a snare, a pulsing bass), from the hayloft on.
 * It plays the score of music_stables_score.h; the same length as its twin, so music_track_for_game can pass from one to the other while the loop goes on.
 */
#ifndef BERNIE_MUSIC_STABLES_TENSE_H
#define BERNIE_MUSIC_STABLES_TENSE_H

#include <stdbool.h>

#include "sound/music.h"

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_stables_tense_render(Music *out);

#endif /* BERNIE_MUSIC_STABLES_TENSE_H */
