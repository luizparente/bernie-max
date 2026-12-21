/*
 * sfx_piranhas.[ch] - The Icefang Piranhas: the ripple of a shadow under the water, the burst of a leap, the splash back and the squeal of a blow.
 */
#include "sound/sfx_piranhas.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_piranhas(Sfx *sfx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        const Piranha *piranha = &game->falls.piranhas.items[i];
        const float x = piranha->body.pos.x + piranha->body.size.x / 2.0f;
        if (piranha->events & PIRANHA_EVENT_RIPPLE) {
            sfx_emit(sfx, game, SOUND_PIRANHA_RIPPLE, x, SPREAD);
        }
        if (piranha->events & PIRANHA_EVENT_LEAP) {
            sfx_emit(sfx, game, SOUND_PIRANHA_LEAP, x, SPREAD);
        }
        if (piranha->events & PIRANHA_EVENT_SPLASH) {
            sfx_emit(sfx, game, SOUND_PIRANHA_SPLASH, x, SPREAD);
        }
        if (piranha->events & PIRANHA_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_PIRANHA_HIT, x, SPREAD);
        }
    }
}
