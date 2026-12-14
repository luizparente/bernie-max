/*
 * sfx_claire.[ch] - Sounds of Claire (see the header).
 */
#include "sound/sfx_claire.h"

#include "sound/sfx_emit.h"

#define SFX_CLAIRE_PITCH 1.28f          /* her jump and punch are his, this much higher */
#define SFX_CLAIRE_SPREAD 0.03f

void sfx_observe_claire(Sfx *sfx, const Game *game)
{
    const Claire *claire = &game->claire;
    if (!claire->present) {
        sfx->claire_was_jumping = false;
        sfx->claire_was_punching = false;
        return;
    }
    const float x = claire_center_x(claire);
    const Player *her = &claire->player;
    if (her->jumping && !sfx->claire_was_jumping && !her->somersaulting) {
        sfx_emit_pitched(sfx, game, SOUND_JUMP, x, SFX_CLAIRE_PITCH, 0.0f);
    }
    if (her->somersaulting && !sfx->claire_was_somersault) {
        sfx_emit_pitched(sfx, game, SOUND_DOUBLE_JUMP, x, SFX_CLAIRE_PITCH, 0.0f);
    }
    sfx->claire_was_somersault = her->somersaulting;
    const bool punching = her->punch_timer > 0.0f && !her->lantern_cast;
    if (punching && !sfx->claire_was_punching) {
        sfx_emit_pitched(sfx, game, SOUND_PUNCH, x, SFX_CLAIRE_PITCH, SFX_CLAIRE_SPREAD);
    }
    sfx->claire_was_jumping = her->jumping;
    sfx->claire_was_punching = punching;
    if (claire->events & CLAIRE_EVENT_REJOIN) {
        sfx_emit(sfx, game, SOUND_CLAIRE_HOP, x, 0.0f);
    }
}
