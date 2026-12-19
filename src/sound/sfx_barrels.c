/*
 * sfx_barrels.[ch] - The rolling cargo: the rumble that warns, a hop, a burst.
 */
#include "sound/sfx_barrels.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_barrels(Sfx *sfx, const Game *game)
{
    if (!game->wreck.present) {
        return;
    }
    for (int i = 0; i < MAX_BARRELS; i++) {
        const Barrel *barrel = &game->wreck.barrels.items[i];
        const float x = barrel->body.pos.x + barrel->body.size.x / 2.0f;
        if (barrel->events & BARREL_EVENT_WARN) {
            sfx_emit(sfx, game, SOUND_BARREL_RUMBLE, sfx_player_x(game), 0.0f);
        }
        if (barrel->events & BARREL_EVENT_BOUNCE) {
            sfx_emit(sfx, game, SOUND_BARREL_BOUNCE, x, SPREAD);
        }
        if (barrel->events & (BARREL_EVENT_POP | BARREL_EVENT_BURST)) {
            sfx_emit(sfx, game, SOUND_BARREL_BURST, x, SPREAD);
        }
    }
}
