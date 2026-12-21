/*
 * game_stables_music.[ch] - Which of Reindeer Stables' two tracks plays (see game_stables_music.h).
 */
#include "world/game_stables_music.h"

#include <stddef.h>

#include "core/config.h"

bool game_in_stables_loft(const Game *game)
{
    if (game == NULL || !game->stables.present) {
        return false;
    }
    return (int)(game->player.body.pos.x / (float)TILE_SIZE) >= game->stables.layout.loft_first;
}
