/*
 * sfx_movers.[ch] - The workshop's catwalks, lifts and pistons (see sfx_movers.h).
 */
#include "sound/sfx_movers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_movers(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &game->workshop.movers.items[i];
        if (mover->events & MOVER_EVENT_REVERSE) {
            sfx_emit(sfx, game, game->fort.present ? SOUND_SLIDER_SCRAPE : SOUND_MOVER_CLUNK, mover->pos.x + mover->width / 2.0f, SPREAD);       /* the fort's sliding ice blocks grind */
        }
        if (mover->events & MOVER_EVENT_CLICK) {                                       /* a gear platform's notch */
            sfx_emit(sfx, game, SOUND_GEAR_TICK, mover->pos.x + mover->width / 2.0f, SPREAD);
        }
    }
}
