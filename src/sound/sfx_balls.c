/*
 * sfx_balls.[ch] - Snowballs bursting on whatever they hit.
 */
#include "sound/sfx_balls.h"

#include "core/config.h"
#include "sound/sfx_emit.h"

#define SFX_IMPACT_PITCH_SPREAD 0.08f

void sfx_observe_balls(Sfx *sfx, const Game *game, const ProjectilePool *pool,
                       int first)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *ball = &pool->items[i];
        const int slot = first + i;
        const bool expired = sfx->ball_age[slot] + 1.5f * TICK_DT >= SNOWBALL_LIFETIME;
        if (sfx->ball_state[slot] == PROJECTILE_FLYING &&
            ball->state == PROJECTILE_BURST && !expired) {
            sfx_emit(sfx, game, SOUND_SNOWBALL_HIT,
                 ball->body.pos.x + ball->body.size.x / 2.0f,
                 SFX_IMPACT_PITCH_SPREAD);
        }
        sfx->ball_state[slot] = ball->state;
        sfx->ball_age[slot] = ball->state == PROJECTILE_FLYING ? ball->timer : 0.0f;
    }
}
