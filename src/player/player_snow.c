/*
 * player_snow.[ch] - The snow cycle: scooping, throwing a snowball or a cane,
 *   and the poses of both.
 */
#include "player/player_snow.h"

#include <string.h>

#include "core/config.h"
#include "player/player_body.h"

/*
 * ---- Scooping and throwing snow ----------------------------------------------
 * Holding Shift on a snowy surface runs a cycle (see PLAYER_SNOW_* in
 * tuning.h) that repeats for as long as Shift stays down, with a rest between
 * throws that sets the rate of fire. The ball leaves his hand at
 * PLAYER_SNOW_RELEASE; until then letting go of Shift, leaving the snow or
 * ducking aborts the cycle and no ball is thrown (and costs no rest).
 */
static void release_snowball(const Player *player, TileMap *map,
                             ProjectilePool *projectiles, DebrisPool *debris)
{
    const Body *body = &player->body;
    /* Starts a pixel inside the hand so it leaves from the fist. */
    const Vec2 origin = {
        player->facing == FACING_RIGHT ? body->pos.x + body->size.x - 1.0f
                                       : body->pos.x - SNOWBALL_SIZE + 1.0f,
        player_feet_y(player) - PLAYER_SNOW_HAND_TOP
    };
    projectile_spawn(projectiles, map, debris, origin, player->facing);
}

static void release_cane(const Player *player, TileMap *map,
                         ProjectilePool *projectiles, DebrisPool *debris)
{
    const Body *body = &player->body;
    const Vec2 origin = {
        player->facing == FACING_RIGHT ? body->pos.x + body->size.x - 1.0f
                                       : body->pos.x - CANE_THROWN_SIZE + 1.0f,
        /* Centred on the hand, where a snowball's middle would be. */
        player_feet_y(player) - PLAYER_SNOW_HAND_TOP + SNOWBALL_SIZE / 2.0f -
            CANE_THROWN_SIZE / 2.0f
    };
    projectile_spawn_cane(projectiles, map, debris, origin, player->facing);
}

static void end_cycle(Player *player)
{
    player->snow_active = false;
    player->cane_throw = false;
    player->cane_grabbed = false;
}

void player_snow_advance(Player *player, const Input *input, TileMap *map,
                         CaneField *canes, ProjectilePool *projectiles,
                         DebrisPool *debris)
{
    if (!player->snow_active) {
        return;
    }

    /*
     * A snow cycle needs snow underfoot and Shift down until the ball leaves.
     * A cane cycle only needs the ground and Shift until the cane is in his
     * hand; after that it is his and the throw goes ahead.
     */
    const bool cane = player->cane_throw;
    const bool committed = cane ? player->cane_grabbed : player->snow_thrown;
    /* A cane already in his hand can be thrown from anywhere, in the air too. */
    const bool grounded = cane ? (player->cane_grabbed || player->on_ground)
                               : player->on_snow;
    const bool aborted = !grounded || player->ducking ||
                         player->stagger_timer > 0.0f ||
                         (!committed && !input_is_held(input, BUTTON_SNOW));
    if (aborted) {
        /* Ducking with the cane already in his hand keeps it: as a sword (a
         * sword he was already wielding keeps the hits it had left). */
        if (cane && player->cane_grabbed && !player->snow_thrown &&
            player->sword_hits == 0) {
            player->sword_hits = player->grabbed_hits > 0 ? player->grabbed_hits
                                                          : PLAYER_SWORD_HITS;
        }
        end_cycle(player);
        return;
    }

    player->snow_time += TICK_DT;
    if (cane && !player->cane_grabbed &&
        player->snow_time >= PLAYER_SNOW_SCOOP_END) {
        const Cane *grabbed = &canes->items[player->cane_target];
        player->grabbed_hits = grabbed->hits_left > 0 ? grabbed->hits_left
                                                      : PLAYER_SWORD_HITS;
        canes_take(canes, player->cane_target);
        player->cane_grabbed = true;
    }
    if (!player->snow_thrown && player->snow_time >= PLAYER_SNOW_RELEASE) {
        if (cane && player->grabbed_hits >= ICY_SWORD_HITS) {
            player->sword_hits = player->grabbed_hits;      /* the Icy Sword is taken, never thrown */
        } else if (cane) {
            release_cane(player, map, projectiles, debris);
            player->sword_hits = 0;             /* it has left his hand */
        } else {
            release_snowball(player, map, projectiles, debris);
        }
        player->snow_thrown = true;
    }
    if (player->snow_time >= PLAYER_SNOW_DURATION) {
        end_cycle(player);
        player->snow_cooldown = PLAYER_SNOW_COOLDOWN;   /* the rate of fire */
    }
}

void player_snow_try_start(Player *player, const Input *input,
                           const CaneField *canes,
                           const ProjectilePool *projectiles)
{
    const bool sword = player_has_sword(player);
    const bool wanted = sword ? input_was_pressed(input, BUTTON_SNOW)
                              : input_is_held(input, BUTTON_SNOW);
    if (!wanted || player_sword_is_icy(player) || player->has_boomerang || player->has_lantern || player->ducking || player_is_busy(player) ||
        player->stagger_timer > 0.0f || player->snow_cooldown > 0.0f ||
        !projectile_pool_has_room(projectiles)) {
        return;
    }

    if (sword) {
        /* The cane is already in his hand: straight to the wind-up, standing
         * or in the air (then he is not planted: he flies on as he was). */
        player->throw_airborne = !player->on_ground;
        player->cane_throw = true;
        player->cane_grabbed = true;
        player->snow_active = true;
        player->snow_thrown = false;
        player->snow_time = PLAYER_SNOW_SCOOP_END;
        return;
    }

    /* Scooping snow and grabbing a cane from the ground need him standing. */
    if (!player->on_ground) {
        return;
    }
    const int cane = canes != NULL
        ? canes_touching(canes, body_rect(&player->body)) : -1;
    if (cane >= 0) {
        player->cane_throw = true;
        player->cane_grabbed = false;
        player->cane_target = cane;
    } else if (!player->on_snow) {
        return;
    }
    player->throw_airborne = false;
    player->snow_active = true;
    player->snow_thrown = false;
    player->snow_time = 0.0f;
}

PlayerPose player_cane_air_pose(const Player *player)
{
    if (player->snow_time < PLAYER_SNOW_WIND_END) {
        return PLAYER_POSE_CANE_WIND_AIR;
    }
    return player->snow_thrown ? PLAYER_POSE_THROW_AIR
                               : PLAYER_POSE_CANE_SWING_AIR;
}

PlayerPose player_snow_pose(const Player *player)
{
    if (player->snow_time < PLAYER_SNOW_BEND_END) {
        return PLAYER_POSE_SNOW_BEND;
    }
    if (player->snow_time < PLAYER_SNOW_SCOOP_END) {
        return PLAYER_POSE_SNOW_SCOOP;
    }
    if (player->snow_time < PLAYER_SNOW_WIND_END) {
        return player->cane_throw ? PLAYER_POSE_CANE_WIND
                                  : PLAYER_POSE_SNOW_WIND;
    }
    if (player->snow_thrown) {
        return PLAYER_POSE_SNOW_THROW;
    }
    return player->cane_throw ? PLAYER_POSE_CANE_SWING
                              : PLAYER_POSE_SNOW_SWING;
}
