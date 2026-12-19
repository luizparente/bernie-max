/*
 * sfx_ship_bells.[ch] - The ship's bells: they ring as he passes.
 */
#include "sound/sfx_ship_bells.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_ship_bells(Sfx *sfx, const Game *game)
{
    if (game->wreck.present && (game->wreck.props.events & WRECK_PROP_EVENT_BELL)) {
        sfx_emit(sfx, game, SOUND_SHIP_BELL, sfx_player_x(game), SPREAD);
    }
}
