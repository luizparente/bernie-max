/*
 * music_stables.[ch] - "Hay and Lanterns" (see music_stables.h).
 */
#include "sound/music_stables.h"

#include "sound/music_stables_score.h"

bool music_stables_render(Music *out)
{
    return music_stables_score_render(out, false);
}
