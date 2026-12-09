/*
 * sfx_penguins.[ch] - A penguin struck, and struck again.
 */
#include "sound/sfx_penguins.h"

#include "sound/sfx_emit.h"

#define SFX_PENGUIN_PITCH_SPREAD 0.04f

int8_t sfx_penguin_state_of(const Penguin *penguin)
{
    return penguin->active ? (int8_t)penguin->state : (int8_t)-1;
}

void sfx_observe_penguins(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &game->penguins.items[i];
        const int8_t now = sfx_penguin_state_of(penguin);
        const int8_t before = sfx->penguin_state[i];
        if (now == PENGUIN_FLYING && before >= 0 && before != PENGUIN_FLYING) {
            const float x = penguin->body.pos.x + penguin->body.size.x / 2.0f;
            const bool worm = penguin->species == SPECIES_WORM;     /* the same blows, another creature's cry */
            sfx_emit(sfx, game, worm ? SOUND_WORM_HIT
                                     : (before == PENGUIN_DAZED ? SOUND_PENGUIN_BANISH : SOUND_PENGUIN_HIT),
                 x, SFX_PENGUIN_PITCH_SPREAD);
        }
        sfx->penguin_state[i] = now;
    }
}
