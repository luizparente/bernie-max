/*
 * sfx_workshop.[ch] - The Elf Workshop's ending (see sfx_workshop.h).
 */
#include "sound/sfx_workshop.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_workshop(Sfx *sfx, const Game *game)
{
    if (game->params.theme == LEVEL_THEME_WORKSHOP && game->clear_ticks == 1) {
        sfx_emit(sfx, game, SOUND_WORKSHOP_WIND_DOWN, sfx_player_x(game), 0.0f);
    }
}
