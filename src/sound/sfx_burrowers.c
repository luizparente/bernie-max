/*
 * sfx_burrowers.[ch] - The worms in the floor: bursting out, and recoiling from a blow.
 */
#include "sound/sfx_burrowers.h"

#include "sound/sfx_emit.h"

#define SFX_BURROWER_PITCH_SPREAD 0.05f

void sfx_observe_burrowers(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_BURROWERS; i++) {
        const Burrower *burrower = &game->burrowers.items[i];
        if (burrower->events & BURROWER_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_WORM_BURST, burrower->spot.x, SFX_BURROWER_PITCH_SPREAD);
        }
        if (burrower->events & BURROWER_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_WORM_HIT, burrower->spot.x, SFX_BURROWER_PITCH_SPREAD);
        }
    }
}
