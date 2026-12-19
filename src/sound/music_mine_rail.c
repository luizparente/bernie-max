/*
 * music_mine_rail.[ch] - "Runaway" (see music_mine_rail.h).
 */
#include "sound/music_mine_rail.h"

#include "sound/music_mine_score.h"

bool music_mine_rail_render(Music *out)
{
    return music_mine_score_render(out, MINE_SCORE_RAIL);
}
