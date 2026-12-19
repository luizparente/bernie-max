/*
 * music_wreck.[ch] - "Frozen Shanty" (see music_wreck.h).
 */
#include "sound/music_wreck.h"

#include "sound/music_wreck_score.h"

bool music_wreck_render(Music *out)
{
    return music_wreck_score_render(out, false);
}
