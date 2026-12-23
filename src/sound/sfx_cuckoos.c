/*
 * sfx_cuckoos.[ch] - The Cuckoo Sentries: the chime of the door, the spring that throws one out, the castanet clack of its wings, the door shutting behind it and the squawk as it is struck.
 */
#include "sound/sfx_cuckoos.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f
void sfx_observe_cuckoos(Sfx *sfx, const Game *game)
{
    if (!game->clocktower.present) {
        return;
    }
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        const Cuckoo *cuckoo = &game->clocktower.cuckoos.items[i];
        const float x = cuckoo->body.pos.x + cuckoo->body.size.x / 2.0f;
        if (cuckoo->events & CUCKOO_EVENT_CHIME) {
            sfx_emit(sfx, game, SOUND_SENTRY_CHIME, x, SPREAD);
        }
        if (cuckoo->events & CUCKOO_EVENT_LAUNCH) {
            sfx_emit(sfx, game, SOUND_SENTRY_LAUNCH, x, SPREAD);
        }
        if (cuckoo->events & CUCKOO_EVENT_CLACK) {
            sfx_emit(sfx, game, SOUND_SENTRY_CLACK, x, SPREAD);
        }
        if (cuckoo->events & CUCKOO_EVENT_SHUT) {
            sfx_emit(sfx, game, SOUND_SENTRY_SHUT, x, SPREAD);
        }
        if (cuckoo->events & CUCKOO_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_SENTRY_HIT, x, SPREAD);
        }
    }
}
