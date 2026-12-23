#include "player/player_glide.h"
#include "player/player.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_body.h"
#include "player/player_boomerang.h"
#include "player/player_climb.h"
#include "player/player_duck.h"
#include "player/player_hands.h"
#include "player/player_jump.h"
#include "player/player_punch.h"
#include "player/player_lantern.h"
#include "player/player_run.h"
#include "player/player_shield.h"
#include "player/player_snow.h"

float player_stand_height(const Player *player)
{
    return PLAYER_HEIGHT * (player->stature > 0.0f ? player->stature : 1.0f);
}

float player_duck_height(const Player *player)
{
    return PLAYER_DUCK_HEIGHT * (player->stature > 0.0f ? player->stature : 1.0f);
}

void player_init_sized(Player *player, Vec2 feet, float stature)
{
    memset(player, 0, sizeof *player);
    player->stature = stature;
    const float height = player_stand_height(player);
    player->body.size = (Vec2){ PLAYER_WIDTH, height };
    player->body.pos = (Vec2){ feet.x - PLAYER_WIDTH / 2.0f, feet.y - height };
    player->facing = FACING_RIGHT;
}

void player_init(Player *player, Vec2 feet)
{
    player_init_sized(player, feet, 1.0f);
}

void player_respawn(Player *player, Vec2 feet)
{
    const Facing facing = player->facing;
    const float stature = player->stature;

    player_init_sized(player, feet, stature > 0.0f ? stature : 1.0f);
    player->facing = facing;
    player->invulnerable_timer = RESPAWN_INVULNERABLE_TIME;
    player->dropping_in = true;
}

static void tick_timers(Player *player, const Input *input)
{
    player->coyote_timer = player->on_ground
        ? PLAYER_COYOTE_TIME
        : maxf(player->coyote_timer - TICK_DT, 0.0f);

    player->jump_buffer_timer = input_was_pressed(input, BUTTON_JUMP)
        ? PLAYER_JUMP_BUFFER_TIME
        : maxf(player->jump_buffer_timer - TICK_DT, 0.0f);

    player->punch_timer = maxf(player->punch_timer - TICK_DT, 0.0f);
    player->uppercut_timer = maxf(player->uppercut_timer - TICK_DT, 0.0f);
    player->snow_cooldown = maxf(player->snow_cooldown - TICK_DT, 0.0f);
    player->stagger_timer = maxf(player->stagger_timer - TICK_DT, 0.0f);
    player->sticky_timer = maxf(player->sticky_timer - TICK_DT, 0.0f);
    player->invulnerable_timer = maxf(player->invulnerable_timer - TICK_DT, 0.0f);
}

/*
 * Gravity is integrated kick-drift-kick (velocity Verlet): half the velocity
 * change before the move and half after. For a constant acceleration this
 * reproduces the exact parabola h = v^2 / 2g, whatever the tick rate.
 */
static void kick_gravity(Player *player, float seconds)
{
    Vec2 *vel = &player->body.vel;
    vel->y = minf(vel->y + GRAVITY * seconds, PLAYER_MAX_FALL_SPEED);
}

bool player_bump(Player *player, int dir)
{
    if (player->invulnerable_timer > 0.0f) {
        return false;
    }
    player->body.vel = (Vec2){ (float)(dir < 0 ? -1 : 1) * PLAYER_BUMP_SPEED,
                               -PLAYER_BUMP_HOP };
    player->on_ground = false;
    player->jumping = false;
    player->climbing = false;                       /* knocked off a ladder */
    player->climb_lock = true;
    player->stagger_timer = PLAYER_STAGGER_TIME;
    player->invulnerable_timer = PLAYER_INVULNERABLE_TIME;
    return true;
}

void player_update(Player *player, const Input *input, TileMap *map,
                   CaneField *canes, BoomerangPickup *boomerang_item,
                   FireLanternPickup *lantern_item, PenguinField *penguins,
                   ProjectilePool *projectiles, DebrisPool *debris,
                   Fireball *fireball)
{
    const int dir = input_axis_x(input);

    tick_timers(player, input);
    if (player->swinging) {
        if (dir != 0) {
            player_update_facing(player, dir);
        }
        return;                                 /* on a rope: the swing moves him (game_rings.h) */
    }
    player_update_ducking(player, input, map);
    if (player_update_climb(player, input, map)) {
        return;
    }
    player_try_pick_up(player, input, canes, boomerang_item, lantern_item);
    player_lantern_advance(player, fireball);
    player_snow_advance(player, input, map, canes, projectiles, debris);
    player_boom_advance(player);
    if (!player->snow_active && !player->boom_active) {
        player->throw_airborne = false;     /* that throw is over */
    }
    player_update_facing(player, dir);
    player->on_ice = player->on_ground && player_standing_on_ice(player, map);
    /* Reeling from a shove he cannot steer: the momentum carries him. */
    player_update_horizontal(player, input, player->stagger_timer > 0.0f ? 0 : dir);
    player_update_jump(player, input, map);
    player_shield_update(player, input);
    kick_gravity(player, TICK_DT / 2.0f);

    /* A falling somersault smashes what is under it before he would land. */
    Rect stomp;
    if (player_stomp_rect(player, &stomp)) {
        player_break_tiles(map, stomp, debris);
        if (penguins != NULL) {
            const int toward = player->body.vel.x < 0.0f ? -1
                : (player->body.vel.x > 0.0f ? 1 : (int)player->facing);
            penguins_strike(penguins, stomp, toward);
        }
    }

    /* Landing is detected by the downward push gravity applies every tick. */
    const Contacts contacts = player->dropping_in ? physics_move_dropping(map, &player->body, TICK_DT)
        : player->on_steps ? physics_move_on_steps(map, &player->body, TICK_DT)
                           : physics_move(map, &player->body, TICK_DT);
    player->on_ground = contacts.bottom;
    player->dropping_in = player->dropping_in && !contacts.bottom;
    if (contacts.bottom) {
        player->on_steps = !player_standing_on_solid(player, map);      /* landed on a one-way tile, or on solid ground */
    }
    if (contacts.top) {
        player_bump_head(player, map, debris);
    }
    if (!contacts.bottom) {
        kick_gravity(player, TICK_DT / 2.0f);   /* grounded: velocity stays 0 */
    }
    if (player->on_ground) {
        player->somersaulting = false;
        player->somersault_used = false;
    }
    player->on_snow = player->on_ground && player_standing_on_snow(player, map);
    player->present_overhead = !player->on_ground &&
                               player_present_overhead(player, map);

    player_glide(player, input);        /* the Silver Crane Fan opens over his head (nothing without it) */

    if (player->on_ground) {
        player->walk_distance += fabsf(player->body.vel.x) * TICK_DT;
    } else {
        player->walk_distance = 0.0f;
    }

    player_try_punch(player, input, map, penguins, debris);
    player_lantern_try_cast(player, input, fireball);
    player_snow_try_start(player, input, canes, projectiles);
    player_boom_try_start(player, input);
}
