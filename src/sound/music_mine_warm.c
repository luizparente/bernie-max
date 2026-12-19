/*
 * music_mine_warm.[ch] - "Lamplight" (see music_mine_warm.h).
 */
#include "sound/music_mine_warm.h"

#include "sound/music_mine_score.h"

bool music_mine_warm_render(Music *out)
{
    return music_mine_score_render(out, MINE_SCORE_WARM);
}
