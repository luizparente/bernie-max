/*
 * sfx_courtiers.[ch] - The Frost Courtiers (see sfx_courtiers.h).
 */
#include "sound/sfx_courtiers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f

void sfx_observe_courtiers(Sfx *sfx, const Game *game)
{
    static const uint8_t k_events[5] = { COURTIER_EVENT_GLIDE, COURTIER_EVENT_BOW, COURTIER_EVENT_RAISE, COURTIER_EVENT_SPIN, COURTIER_EVENT_STRUCK };
    static const SoundId k_sounds[5] = { SOUND_COURTIER_GLIDE, SOUND_COURTIER_BOW, SOUND_COURTIER_RAISE, SOUND_COURTIER_SPIN, SOUND_COURTIER_HIT };
    for (int i = 0; i < MAX_COURTIERS; i++) {
        const Courtier *c = &game->halls.courtiers.items[i];
        for (int e = 0; c->active && e < 5; e++) {
            if (c->events & k_events[e]) {
                sfx_emit(sfx, game, k_sounds[e], c->body.pos.x, SPREAD);
            }
        }
    }
}
