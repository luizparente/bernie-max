/*
 * music_mine.[ch] - "Deep Quiet" (see music_mine.h).
 */
#include "sound/music_mine.h"

#include "sound/music_mine_score.h"

bool music_mine_render(Music *out)
{
    return music_mine_score_render(out, MINE_SCORE_DEEP);
}
