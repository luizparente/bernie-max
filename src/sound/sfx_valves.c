/*
 * sfx_valves.[ch] - The workshop's valve wheels and levers (see sfx_valves.h).
 */
#include "sound/sfx_valves.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_valves(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_VALVES; i++) {
        const Valve *valve = &game->workshop.valves.items[i];
        if (valve->events & VALVE_EVENT_TURN) {
            sfx_emit(sfx, game, SOUND_VALVE_TURN, valve->pos.x, SPREAD);
        }
    }
}
