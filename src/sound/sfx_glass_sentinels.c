/*
 * sfx_glass_sentinels.[ch] - The Glass Sentinels (see sfx_glass_sentinels.h).
 */
#include "sound/sfx_glass_sentinels.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f

void sfx_observe_glass_sentinels(Sfx *sfx, const Game *game)
{
    static const uint8_t k_events[5] = { SENTINEL_EVENT_STEP, SENTINEL_EVENT_PLANT, SENTINEL_EVENT_STAMP, SENTINEL_EVENT_HURT, SENTINEL_EVENT_STRUCK };
    static const SoundId k_sounds[5] = { SOUND_SENTINEL_STEP, SOUND_SENTINEL_PLANT, SOUND_SENTINEL_STAMP, SOUND_SENTINEL_HURT, SOUND_SENTINEL_BREAK };
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        const GlassSentinel *g = &game->halls.sentinels.items[i];
        for (int e = 0; g->active && e < 5; e++) {
            if (g->events & k_events[e]) {
                sfx_emit(sfx, game, k_sounds[e], g->body.pos.x, SPREAD);
            }
        }
    }
}
