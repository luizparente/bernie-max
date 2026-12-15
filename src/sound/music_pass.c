/*
 * music_pass.[ch] - "Moonlit Pass" (see music_pass.h).
 */
#include "sound/music_pass.h"

#include "sound/music_pass_score.h"

bool music_pass_render(Music *out)
{
    return music_pass_score_render(out, false);
}
