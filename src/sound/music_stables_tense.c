/*
 * music_stables_tense.[ch] - "Hayloft Gallop" (see music_stables_tense.h).
 */
#include "sound/music_stables_tense.h"

#include "sound/music_stables_score.h"

bool music_stables_tense_render(Music *out)
{
    return music_stables_score_render(out, true);
}
