/*
 * music_wreck_guns.[ch] - "Guns Awake": the same score as "Frozen Shanty" with the cannons' rhythm under it (a boom on every bar, a rattle on the eighths), for as long as a fuse burns
 * or cargo rolls (music_tracks.h).
 */
#ifndef BERNIE_MUSIC_WRECK_GUNS_H
#define BERNIE_MUSIC_WRECK_GUNS_H

#include <stdbool.h>

#include "sound/music.h"

/* Renders the loop into `out` (release it with music_free). False, `out` empty, when memory runs out. */
bool music_wreck_guns_render(Music *out);

#endif /* BERNIE_MUSIC_WRECK_GUNS_H */
