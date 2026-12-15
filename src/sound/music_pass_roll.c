/*
 * music_pass_roll.[ch] - "Avalanche" (see music_pass_roll.h).
 */
#include "sound/music_pass_roll.h"

#include "sound/music_pass_score.h"

bool music_pass_roll_render(Music *out)
{
    return music_pass_score_render(out, true);
}
