/*
 * sfx_trundlers.[ch] - The Tin Soldier Trundlers (see sfx_trundlers.h).
 */
#include "sound/sfx_trundlers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_trundlers(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        const Trundler *trundler = &game->workshop.trundlers.items[i];
        const float x = trundler->body.pos.x + trundler->body.size.x / 2.0f;
        if (trundler->events & TRUNDLER_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_TRUNDLER_STEP, x, SPREAD);
        }
        if (trundler->events & TRUNDLER_EVENT_STOMPED) {
            sfx_emit(sfx, game, SOUND_TRUNDLER_TOPPLE, x, SPREAD);
        }
        if (trundler->events & TRUNDLER_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_TRUNDLER_CLANG, x, SPREAD);
        }
    }
}
