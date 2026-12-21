/*
 * sfx_walruses.[ch] - The Walrus Bruisers: a heavy plodding step, the bellow as it rears, the slam and the crack that races across the ice, and a grunt of pain.
 */
#include "sound/sfx_walruses.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_walruses(Sfx *sfx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    for (int i = 0; i < MAX_WALRUSES; i++) {
        const Walrus *walrus = &game->falls.walruses.items[i];
        const float x = walrus->body.pos.x + walrus->body.size.x / 2.0f;
        if (walrus->events & WALRUS_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_WALRUS_STEP, x, SPREAD);
        }
        if (walrus->events & WALRUS_EVENT_REAR) {
            sfx_emit(sfx, game, SOUND_WALRUS_BELLOW, x, SPREAD);
        }
        if (walrus->events & WALRUS_EVENT_SLAM) {
            sfx_emit(sfx, game, SOUND_WALRUS_SLAM, x, SPREAD);
            sfx_emit(sfx, game, SOUND_WALRUS_CRACK, x, SPREAD);
        }
        if (walrus->events & (WALRUS_EVENT_HURT | WALRUS_EVENT_STRUCK)) {
            sfx_emit(sfx, game, SOUND_WALRUS_HIT, x, SPREAD);
        }
    }
}
