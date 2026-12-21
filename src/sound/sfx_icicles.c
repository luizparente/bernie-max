/*
 * sfx_icicles.[ch] - The sounds of the icicle clusters (see sfx_icicles.h).
 */
#include "sound/sfx_icicles.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f

static void field(Sfx *sfx, const Game *game, const IcicleField *icicles)
{
    for (int i = 0; i < MAX_ICICLES; i++) {
        const Icicle *icicle = &icicles->items[i];
        if (icicle->events & ICICLE_EVENT_SHAKE) {
            sfx_emit(sfx, game, SOUND_ICICLE_SHAKE, icicle->x, SPREAD);
        }
        if (icicle->events & ICICLE_EVENT_FALL) {
            sfx_emit(sfx, game, SOUND_ICICLE_DROP, icicle->x, SPREAD);
        }
        if (icicle->events & ICICLE_EVENT_SHATTER) {
            sfx_emit(sfx, game, SOUND_ICICLE_SHATTER, icicle->x, SPREAD);
        }
    }
}

void sfx_observe_icicles(Sfx *sfx, const Game *game)
{
    field(sfx, game, &game->pass.icicles);
    field(sfx, game, &game->wreck.icicles);
    field(sfx, game, &game->fort.icicles);
    field(sfx, game, &game->falls.icicles);
}
