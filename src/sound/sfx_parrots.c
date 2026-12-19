/*
 * sfx_parrots.[ch] - The Spectral Parrots: the squawk, the swoop, the wing beats, the struck ghost.
 */
#include "sound/sfx_parrots.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_parrots(Sfx *sfx, const Game *game)
{
    if (!game->wreck.present) {
        return;
    }
    for (int i = 0; i < MAX_PARROTS; i++) {
        const Parrot *parrot = &game->wreck.parrots.items[i];
        const float x = parrot->body.pos.x + parrot->body.size.x / 2.0f;
        if (parrot->events & PARROT_EVENT_SQUAWK) {
            sfx_emit(sfx, game, SOUND_PARROT_SQUAWK, x, SPREAD);
        }
        if (parrot->events & PARROT_EVENT_DIVE) {
            sfx_emit(sfx, game, SOUND_PARROT_DIVE, x, SPREAD);
        }
        if (parrot->events & PARROT_EVENT_FLAP) {
            sfx_emit(sfx, game, SOUND_PARROT_FLAP, x, SPREAD);
        }
        if (parrot->events & PARROT_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_PARROT_HIT, x, SPREAD);
        }
    }
}
