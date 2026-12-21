/*
 * sfx_player.[ch] - Sounds of Bernie himself: jump, punch, hurt, throw, scoop.
 */
#include "sound/sfx_player.h"

#include "sound/sfx_emit.h"

#define SFX_PUNCH_PITCH_SPREAD 0.03f

void sfx_observe_player(Sfx *sfx, const Game *game)
{
    const Player *player = &game->player;
    const bool punching = player->punch_timer > 0.0f && !player->lantern_cast;     /* a cast has its own sound */

    /* The double jump is a second press in the air: it sets `jumping` again, but it has its own sound, so only a take-off from the ground or
     * a ladder is the jump's. */
    if (player->jumping && !sfx->was_jumping && !player->somersaulting) {
        sfx_emit(sfx, game, SOUND_JUMP, sfx_player_x(game), 0.0f);
    }
    if (player->somersaulting && !sfx->was_somersault) {
        sfx_emit(sfx, game, SOUND_DOUBLE_JUMP, sfx_player_x(game), 0.0f);
    }
    sfx->was_somersault = player->somersaulting;
    if (punching && !sfx->was_punching) {
        sfx_emit(sfx, game, player_sword_is_icy(player) ? SOUND_ICY_SWORD_SWING : SOUND_PUNCH, sfx_player_x(game),
                 SFX_PUNCH_PITCH_SPREAD);
    }
    if (player->blow_landed) {                                                    /* his blow landed on a creature, whatever it is */
        sfx_emit(sfx, game, SOUND_BLOW, sfx_player_x(game), SFX_PUNCH_PITCH_SPREAD);
    }
    sfx->was_jumping = player->jumping;
    sfx->was_punching = punching;

    /* His hand goes into the snow when the scoop pose begins (a cane cycle
     * grabs a cane instead: that is the pickup chime). */
    const bool scooping = player->snow_active && !player->cane_throw &&
                          player->snow_time >= PLAYER_SNOW_BEND_END;
    if (scooping && !sfx->was_scooping) {
        sfx_emit(sfx, game, SOUND_SNOW_SCOOP, sfx_player_x(game), SFX_SCOOP_PITCH_SPREAD);
    }
    sfx->was_scooping = scooping;

    /* A snowball or cane leaves his hand in the tick `snow_thrown` turns true;
     * going by him rather than by the projectile, a missile that bursts the
     * instant it is thrown (against a wall) is still heard leaving. */
    const bool released = player->snow_active && player->snow_thrown;
    if (released && !sfx->was_released) {
        sfx_emit(sfx, game, player->cane_throw ? SOUND_CANE_THROW : SOUND_SNOWBALL_THROW,
             sfx_player_x(game), SFX_THROW_PITCH_SPREAD);
    }
    sfx->was_released = released;

    /* The grace period after a shove starts only when a shove lands. */
    const bool hurt = player->invulnerable_timer > 0.0f;
    if (hurt && !sfx->was_hurt) {
        sfx_emit(sfx, game, SOUND_HURT, sfx_player_x(game), 0.0f);
    }
    sfx->was_hurt = hurt;
}
