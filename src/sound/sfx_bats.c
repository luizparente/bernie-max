/*
 * sfx_bats.[ch] - The bats: waking, diving, beating their wings, knocked out.
 */
#include "sound/sfx_bats.h"

#include "sound/sfx_emit.h"

#define SFX_BAT_PITCH_SPREAD 0.06f

void sfx_observe_bats(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_BATS; i++) {
        const Bat *bat = &game->bats.items[i];
        if (bat->events & BAT_EVENT_WAKE) {
            sfx_emit(sfx, game, SOUND_BAT_WAKE, bat->pos.x, SFX_BAT_PITCH_SPREAD);
        }
        if (bat->events & BAT_EVENT_DIVE) {
            sfx_emit(sfx, game, SOUND_BAT_SCREECH, bat->pos.x, SFX_BAT_PITCH_SPREAD);
        }
        if (bat->events & BAT_EVENT_FLAP) {
            sfx_emit(sfx, game, SOUND_BAT_FLAP, bat->pos.x, SFX_BAT_PITCH_SPREAD);
        }
        if (bat->events & BAT_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_BAT_HIT, bat->pos.x, SFX_BAT_PITCH_SPREAD);
        }
    }
}
