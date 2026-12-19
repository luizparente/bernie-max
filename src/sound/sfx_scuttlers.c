/*
 * sfx_scuttlers.[ch] - The Barnacle Scuttlers: a skitter, a rattle as they tuck in, the clank of a blow, and a buried one's rumble and burst.
 */
#include "sound/sfx_scuttlers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_scuttlers(Sfx *sfx, const Game *game)
{
    if (!game->wreck.present) {
        return;
    }
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        const Scuttler *scuttler = &game->wreck.scuttlers.items[i];
        const float x = scuttler->body.pos.x + scuttler->body.size.x / 2.0f;
        if (scuttler->events & SCUTTLER_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_SCUTTLER_SKITTER, x, SPREAD);
        }
        if (scuttler->events & SCUTTLER_EVENT_TUCK) {
            sfx_emit(sfx, game, SOUND_SCUTTLER_TUCK, x, SPREAD);
        }
        if (scuttler->events & SCUTTLER_EVENT_TREMBLE) {
            sfx_emit(sfx, game, SOUND_SCUTTLER_TREMBLE, x, SPREAD);
        }
        if (scuttler->events & SCUTTLER_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_SCUTTLER_BURST, x, SPREAD);
        }
        if (scuttler->events & SCUTTLER_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_SCUTTLER_HIT, x, SPREAD);
        }
    }
}
