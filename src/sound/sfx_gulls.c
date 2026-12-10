/*
 * sfx_gulls.[ch] - The gulls (see sfx_gulls.h).
 */
#include "sound/sfx_gulls.h"

#include "sound/sfx_emit.h"

#define SFX_GULL_PITCH_SPREAD 0.08f

void sfx_observe_gulls(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_GULLS; i++) {
        const Gull *gull = &game->gulls.items[i];
        if (gull->events & GULL_EVENT_NOTICE) {
            sfx_emit(sfx, game, SOUND_GULL_SCREECH, gull->pos.x, SFX_GULL_PITCH_SPREAD);
        }
        if (gull->events & GULL_EVENT_FLAP) {
            sfx_emit(sfx, game, SOUND_GULL_FLAP, gull->pos.x, SFX_GULL_PITCH_SPREAD);
        }
        if (gull->events & GULL_EVENT_PECK) {
            sfx_emit(sfx, game, SOUND_GULL_PECK, gull->pos.x, SFX_GULL_PITCH_SPREAD);
        }
        if (gull->events & GULL_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_GULL_HIT, gull->pos.x, SFX_GULL_PITCH_SPREAD);
        }
    }
}
