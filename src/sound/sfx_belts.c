/*
 * sfx_belts.[ch] - The workshop's conveyor belts (see sfx_belts.h).
 */
#include "sound/sfx_belts.h"

#include "core/config.h"
#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_belts(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_BELTS; i++) {
        const Belt *belt = &game->workshop.belts.items[i];
        const float x = ((float)(belt->first_col + belt->last_col) / 2.0f + 0.5f) * (float)TILE_SIZE;
        if (belt->events & BELT_EVENT_HALT) {
            sfx_emit(sfx, game, SOUND_BELT_HALT, x, SPREAD);
        }
        if (belt->events & BELT_EVENT_FLIP) {
            sfx_emit(sfx, game, SOUND_BELT_FLIP, x, SPREAD);
        }
    }
}
