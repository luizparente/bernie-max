/*
 * sfx_snowmen.[ch] - Snowmen waking, scooping and throwing.
 */
#include "sound/sfx_snowmen.h"

#include "sound/sfx_emit.h"

void sfx_observe_snowmen(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        const Snowman *snowman = &game->snowmen.items[i];
        if (!snowman->active) {
            continue;
        }
        if (snowman->events & SNOWMAN_EVENT_WAKE) {
            sfx_emit(sfx, game, SOUND_SNOWMAN_AWAKE, snowman->base.x, 0.0f);
        }
        if (snowman->events & SNOWMAN_EVENT_SCOOP) {
            if (sfx->scoop_idle[i] > SFX_SCOOP_GAP_TICKS) {
                sfx_emit(sfx, game, SOUND_SNOW_SCOOP, snowman->base.x,
                     SFX_SCOOP_PITCH_SPREAD);
            }
            sfx->scoop_idle[i] = 0;
        } else if (sfx->scoop_idle[i] <= SFX_SCOOP_GAP_TICKS) {
            sfx->scoop_idle[i]++;
        }
        if (snowman->events & SNOWMAN_EVENT_THROW) {
            sfx_emit(sfx, game, SOUND_SNOWBALL_THROW, snowman->base.x,
                 SFX_THROW_PITCH_SPREAD);
        }
    }
}
