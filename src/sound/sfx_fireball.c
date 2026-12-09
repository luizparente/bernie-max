/*
 * sfx_fireball.[ch] - The Fire Lantern's fireball: leaving his fist, and meeting something.
 */
#include "sound/sfx_fireball.h"

#include "sound/sfx_emit.h"

#define SFX_FIREBALL_PITCH_SPREAD 0.04f

void sfx_observe_fireball(Sfx *sfx, const Game *game)
{
    const Fireball *fireball = &game->fireball;
    if (fireball->events & FIREBALL_EVENT_LAUNCHED) {
        sfx_emit(sfx, game, SOUND_FIREBALL_THROW, sfx_player_x(game), SFX_FIREBALL_PITCH_SPREAD);
    }
    if (fireball->events & (FIREBALL_EVENT_FLARED | FIREBALL_EVENT_STRUCK)) {
        sfx_emit(sfx, game, SOUND_FIREBALL_HIT, fireball->pos.x + FIREBALL_SIZE / 2.0f, SFX_FIREBALL_PITCH_SPREAD);
    }
}
