/*
 * sfx_prism_sprites.[ch] - The Prism Sprites (see sfx_prism_sprites.h).
 */
#include "sound/sfx_prism_sprites.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f

void sfx_observe_prism_sprites(Sfx *sfx, const Game *game)
{
    static const uint8_t k_events[4] = { PRISM_EVENT_TINKLE, PRISM_EVENT_CHIME, PRISM_EVENT_FIRE, PRISM_EVENT_STRUCK };
    static const SoundId k_sounds[4] = { SOUND_PRISM_TINKLE, SOUND_PRISM_CHIME, SOUND_PRISM_FIRE, SOUND_PRISM_HIT };
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        const PrismSprite *s = &game->halls.prisms.items[i];
        for (int e = 0; s->active && e < 4; e++) {
            if (s->events & k_events[e]) {
                sfx_emit(sfx, game, k_sounds[e], s->body.pos.x, SPREAD);
            }
        }
    }
}
