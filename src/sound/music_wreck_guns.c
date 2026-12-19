/*
 * music_wreck_guns.[ch] - "Guns Awake" (see music_wreck_guns.h).
 */
#include "sound/music_wreck_guns.h"

#include "sound/music_wreck_score.h"

bool music_wreck_guns_render(Music *out)
{
    return music_wreck_score_render(out, true);
}
