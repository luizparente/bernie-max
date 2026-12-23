/*
 * sfx_dark_hole.[ch] - The Halls' floor cracking and giving way (world/game_dark_hole.h).
 */
#include "sound/sfx_dark_hole.h"

#include "sound/sfx_emit.h"
#include "world/game_dark_hole.h"

void sfx_observe_dark_hole(Sfx *sfx, const Game *game)
{
    if (game_dark_hole_just_cracked(game)) {
        sfx_emit(sfx, game, SOUND_FLOOR_CRACK, sfx_player_x(game), 0.0f);
    }
    if (game_dark_hole_just_broke(game)) {
        sfx_emit(sfx, game, SOUND_FLOOR_BREAK, sfx_player_x(game), 0.0f);
    }
}
