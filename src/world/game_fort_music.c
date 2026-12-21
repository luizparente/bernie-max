/*
 * game_fort_music.[ch] - Which intensity of the Snow Fort's score he is at (see game_fort_music.h).
 */
#include "world/game_fort_music.h"

#include <stddef.h>

#include "core/config.h"
#include "world/game_player.h"

int fort_music_level(const Game *game)
{
    if (game == NULL || !game->fort.present) {
        return 0;
    }
    const FortLayout *lay = &game->fort.layout;
    const int col = (int)(game_player_center_x(game) / (float)TILE_SIZE);
    if (col >= lay->keep_first) {
        return 2;
    }
    return col >= lay->battlement_first ? 1 : 0;
}
