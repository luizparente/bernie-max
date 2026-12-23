/*
 * player_pose.[ch] - Which pose and which gait frame to show for what he is
 *   doing (read by bernie_anim).
 */
#include "player/player.h"

#include <math.h>

#include "player/player_boomerang.h"
#include "player/player_snow.h"

PlayerPose player_pose(const Player *player)
{
    if (player->climbing) {
        return PLAYER_POSE_CLIMB;
    }
    const bool punching = player->punch_timer > 0.0f;
    const bool moving = player->on_ground &&
                        fabsf(player->body.vel.x) > PLAYER_WALK_MIN_SPEED;

    if (player->ducking) {
        if (punching) {
            return moving ? PLAYER_POSE_PUNCH_DUCK_WALK : PLAYER_POSE_PUNCH_DUCK;
        }
        return moving ? PLAYER_POSE_DUCK_WALK : PLAYER_POSE_DUCK;
    }
    if (player->somersaulting) {
        return PLAYER_POSE_SOMERSAULT;
    }
    if (player->boom_active) {
        return player->on_ground ? player_boom_pose(player) : player_boom_air_pose(player);
    }
    if (player->snow_active) {
        if (player->on_ground) {
            return player_snow_pose(player);
        }
        if (player->cane_throw) {
            return player_cane_air_pose(player);
        }
    }
    if (punching) {
        if (!player->on_ground) {
            return PLAYER_POSE_PUNCH_AIR;
        }
        return moving ? PLAYER_POSE_PUNCH_WALK : PLAYER_POSE_PUNCH;
    }
    if (player->boom_catch_timer > 0.0f && player->on_ground && !moving) {
        return PLAYER_POSE_BOOM_CATCH;
    }
    if (!player->on_ground) {
        const bool reaching = player->present_overhead &&
                              player->body.vel.y < 0.0f;
        return reaching || player->uppercut_timer > 0.0f || player->gliding
            ? PLAYER_POSE_UPPERCUT : PLAYER_POSE_JUMP;
    }
    return moving ? PLAYER_POSE_WALK : PLAYER_POSE_IDLE;
}

int player_climb_step(const Player *player)
{
    return (int)(player->climb_distance / PLAYER_CLIMB_STEP_PX) & 3;
}

int player_walk_step(const Player *player)
{
    return (int)(player->walk_distance / PLAYER_WALK_STRIDE_PX) & 3;
}
