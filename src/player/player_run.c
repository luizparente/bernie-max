/*
 * player_run.[ch] - Walking and running: acceleration, friction, the turn
 *   brake and the speed limits.
 */
#include "player/player_run.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_body.h"

/* A dash (Claire running in after him) is faster than he runs; everyone else is 1. */
static float dash_scale(const Player *player)
{
    return player->run_scale > 0.0f ? player->run_scale : 1.0f;
}

/* Icing on him (the village's snipers) halves his pace for a while. */
static float sticky_scale(const Player *player)
{
    return player->sticky_timer > 0.0f ? (float)STICKY_SPEED_PERCENT / 100.0f : 1.0f;
}

/* Top speed on the ground: ducked he is slower, and holding Shift on snow he
 * is planted and cannot walk at all. */
static float ground_speed_limit(const Player *player, const Input *input)
{
    if (player_snow_key_down(player, input) || player_boom_planted(player)) {
        return 0.0f;
    }
    return (player->ducking ? PLAYER_DUCK_SPEED : PLAYER_MAX_SPEED * dash_scale(player)) * sticky_scale(player);
}

void player_update_horizontal(Player *player, const Input *input, int dir)
{
    Vec2 *vel = &player->body.vel;
    const bool opposing = dir != 0 && signf(vel->x) == -dir;
    float target = (float)dir * PLAYER_MAX_SPEED * dash_scale(player) * sticky_scale(player);
    float rate;

    if (!player->on_ground) {
        rate = dir == 0 ? PLAYER_AIR_DRAG : PLAYER_AIR_ACCEL;
    } else {
        /* Going faster than the limit (a run, then ducking or Shift), he
         * slows down at the ground's friction, ducked with a longer slide;
         * under Shift the limit is zero, so he comes to a stop. */
        const float limit = ground_speed_limit(player, input);
        const float friction = player->on_ice ? ICE_GROUND_FRICTION
                             : player->ducking ? PLAYER_DUCK_FRICTION
                                               : PLAYER_GROUND_FRICTION;
        target = (float)dir * limit;
        if (opposing) {
            rate = player->on_ice ? ICE_TURN_DECEL : PLAYER_TURN_DECEL;
        } else if (dir == 0 || fabsf(vel->x) > limit) {
            rate = friction;
        } else {
            rate = player->on_ice ? ICE_GROUND_ACCEL : PLAYER_GROUND_ACCEL;
        }
    }

    vel->x = approachf(vel->x, target, rate * TICK_DT);
}
