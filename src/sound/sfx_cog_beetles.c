/*
 * sfx_cog_beetles.[ch] - The Cog Beetles: the tick of their clockwork as they walk, the ratchet as they wind up, the snip of the pincers and the clatter as one is struck.
 */
#include "sound/sfx_cog_beetles.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f
void sfx_observe_cog_beetles(Sfx *sfx, const Game *game)
{
    if (!game->clocktower.present) {
        return;
    }
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        const CogBeetle *beetle = &game->clocktower.beetles.items[i];
        const float x = beetle->body.pos.x + beetle->body.size.x / 2.0f;
        if (beetle->events & BEETLE_EVENT_TICK) {
            sfx_emit(sfx, game, SOUND_COG_TICK, x, SPREAD);
        }
        if (beetle->events & BEETLE_EVENT_REAR) {
            sfx_emit(sfx, game, SOUND_COG_REAR, x, SPREAD);
        }
        if (beetle->events & BEETLE_EVENT_NIP) {
            sfx_emit(sfx, game, SOUND_COG_NIP, x, SPREAD);
        }
        if (beetle->events & BEETLE_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_COG_HIT, x, SPREAD);
        }
    }
}
