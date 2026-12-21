/*
 * sfx_geysers.[ch] - The freezing geysers (a hiss and bubbling before the eruption, the boom of it).
 */
#include "sound/sfx_geysers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_geysers(Sfx *sfx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    for (int i = 0; i < MAX_GEYSERS; i++) {
        const Geyser *geyser = &game->falls.geysers.items[i];
        if (geyser->events & GEYSER_EVENT_BUBBLE) {
            sfx_emit(sfx, game, SOUND_GEYSER_BUBBLE, geyser->x, SPREAD);
        }
        if (geyser->events & GEYSER_EVENT_ERUPT) {
            sfx_emit(sfx, game, SOUND_GEYSER_ERUPT, geyser->x, SPREAD);
        }
    }
    const bool riding = game->workshop.riding;                          /* a floe creaks under him as he steps onto it */
    if (riding && !sfx->floe_riding) {
        sfx_emit(sfx, game, SOUND_FLOE_CREAK, sfx_player_x(game), SPREAD);
    }
    sfx->floe_riding = riding;
}
