/*
 * sfx_breaks.[ch] - A breakable wall giving way to a weapon (world/game_breaks.h): the fort's brick-smash and the falls' ice-pierce, as those walls have always sounded.
 */
#include "sound/sfx_breaks.h"

#include "sound/sfx_emit.h"

#include "world/game_breaks.h"

#define SPREAD 0.04f

void sfx_observe_breaks(Sfx *sfx, const Game *game)
{
    const float x = sfx_player_x(game);
    if ((game->break_events & BREAK_EVENT_CRACKED) || (game->fireball.events & FIREBALL_EVENT_SMASHED)) {
        sfx_emit(sfx, game, SOUND_SHIELD_SMASH, x, SPREAD);
    }
    if (game->break_events & BREAK_EVENT_FROST) {
        sfx_emit(sfx, game, SOUND_HARPOON_PIERCE, x, SPREAD);
    }
}
