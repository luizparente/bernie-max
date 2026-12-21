/*
 * sfx_snowlings.[ch] - The Bucket-Helm Snowlings: the bucket clanks on a step, the spoon creaks back and thrusts, and a blow knocks the helm off.
 */
#include "sound/sfx_snowlings.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_snowlings(Sfx *sfx, const Game *game)
{
    if (!game->fort.present) {
        return;
    }
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        const Snowling *snowling = &game->fort.snowlings.items[i];
        const float x = snowling->body.pos.x + snowling->body.size.x / 2.0f;
        if (snowling->events & SNOWLING_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_SNOWLING_CLANK, x, SPREAD);
        }
        if (snowling->events & SNOWLING_EVENT_WINDUP) {
            sfx_emit(sfx, game, SOUND_SNOWLING_WINDUP, x, SPREAD);
        }
        if (snowling->events & SNOWLING_EVENT_THRUST) {
            sfx_emit(sfx, game, SOUND_SNOWLING_JAB, x, SPREAD);
        }
        if (snowling->events & SNOWLING_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_SNOWLING_HIT, x, SPREAD);
        }
    }
}
