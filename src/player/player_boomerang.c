/*
 * player_boomerang.[ch] - The golden boomerang in his hands: the throw, the
 *   catch and their poses.
 */
#include "player/player_boomerang.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_body.h"

/*
 * ---- The golden boomerang ------------------------------------------------------
 * Shift (a fresh press) with the boomerang in his hand runs a throw (see
 * PLAYER_BOOM_* in tuning.h): he coils, winds the arm right back, snaps it
 * through and lets go, and follows through. Until the snap is over he is
 * planted; losing his footing or being shoved before it lets go cancels the
 * throw and he keeps it. The flight itself is boomerang.h's.
 */
Vec2 player_boomerang_hand(const Player *player)
{
    const Body *body = &player->body;
    return (Vec2){
        body->pos.x + body->size.x / 2.0f +
            (float)player->facing * PLAYER_BOOM_HAND_X,
        player_feet_y(player) - (player->ducking ? PLAYER_BOOM_HAND_DUCK_Y
                                          : PLAYER_BOOM_HAND_Y)
    };
}

bool player_boomerang_in_hand(const Player *player)
{
    return player->has_boomerang && !player->boomerang.flying;
}

void player_boom_try_start(Player *player, const Input *input)
{
    if (!player_boomerang_in_hand(player) ||
        !input_was_pressed(input, BUTTON_SNOW) ||
        player->ducking || player->climbing || player_is_busy(player) ||
        player->stagger_timer > 0.0f) {
        return;
    }
    player->throw_airborne = !player->on_ground;
    player->boom_active = true;
    player->boom_time = 0.0f;
}

void player_boom_advance(Player *player)
{
    if (!player->boom_active) {
        return;
    }
    const bool released = player->boom_time >= PLAYER_BOOM_RELEASE;
    const bool moving = fabsf(player->body.vel.x) > PLAYER_WALK_MIN_SPEED;
    if (player->stagger_timer > 0.0f || player->ducking || player->climbing ||
        /* Planted on the ground, losing his footing before the snap cancels it
         * (a throw begun in the air has no footing to lose). */
        (!released && !player->on_ground && !player->throw_airborne) ||
        /* After the snap he may walk off: the standing pose is let go of. (In
         * the air the throw is simply played out in its air frames.) */
        (player->boom_time >= PLAYER_BOOM_PLANTED_END && player->on_ground &&
         moving)) {
        player->boom_active = false;
        return;
    }

    player->boom_time += TICK_DT;
    if (!released && player->boom_time >= PLAYER_BOOM_RELEASE) {
        const Body *body = &player->body;
        const Vec2 origin = {
            body->pos.x + body->size.x / 2.0f +
                (float)player->facing * PLAYER_BOOM_RELEASE_X,
            player_feet_y(player) - PLAYER_BOOM_RELEASE_Y
        };
        boomerang_launch(&player->boomerang, origin, (int)player->facing);
    }
    if (player->boom_time >= PLAYER_BOOM_DURATION) {
        player->boom_active = false;
    }
}

PlayerPose player_boom_air_pose(const Player *player)
{
    if (player->boom_time < PLAYER_BOOM_RELEASE) {
        return PLAYER_POSE_BOOM_WIND_AIR;
    }
    if (player->boom_time < PLAYER_BOOM_SNAP_END) {
        return PLAYER_POSE_BOOM_SNAP_AIR;
    }
    return PLAYER_POSE_BOOM_FOLLOW_AIR;
}

PlayerPose player_boom_pose(const Player *player)
{
    if (player->boom_time < PLAYER_BOOM_COIL_END) {
        return PLAYER_POSE_BOOM_COIL;
    }
    if (player->boom_time < PLAYER_BOOM_RELEASE) {
        return PLAYER_POSE_BOOM_WIND;
    }
    if (player->boom_time < PLAYER_BOOM_SNAP_END) {
        return PLAYER_POSE_BOOM_SNAP;
    }
    return PLAYER_POSE_BOOM_FOLLOW;
}

void player_update_boomerang(Player *player, TileMap *map, PenguinField *penguins,
                             DebrisPool *debris)
{
    player->boom_catch_timer = maxf(player->boom_catch_timer - TICK_DT, 0.0f);
    if (!player->has_boomerang) {
        player->boomerang.events = 0;
        return;
    }
    boomerang_update(&player->boomerang, player_boomerang_hand(player), map,
                     debris, penguins);
    if (player->boomerang.events & BOOMERANG_EVENT_CAUGHT) {
        player->has_boomerang = !player->boom_to_bag;       /* (something else is in his hand by now) */
        player->boom_catch_timer = player->boom_to_bag ? 0.0f : PLAYER_BOOM_CATCH_TIME;
        player->boom_to_bag = false;
    }
}
