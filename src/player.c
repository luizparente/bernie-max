#include "player.h"

#include <math.h>
#include <string.h>

#include "config.h"
#include "mathutil.h"
#include "tuning.h"

void player_init(Player *player, Vec2 feet)
{
    memset(player, 0, sizeof *player);
    player->body.size = (Vec2){ PLAYER_WIDTH, PLAYER_HEIGHT };
    player->body.pos = (Vec2){ feet.x - PLAYER_WIDTH / 2.0f,
                               feet.y - PLAYER_HEIGHT };
    player->facing = FACING_RIGHT;
}

static float feet_y(const Player *player)
{
    return player->body.pos.y + player->body.size.y;
}

static bool is_busy(const Player *player)
{
    return player->punch_timer > 0.0f || player->throw_timer > 0.0f;
}

/* ---- Per-tick steps ----------------------------------------------------- */

static void tick_timers(Player *player, const Input *input)
{
    player->coyote_timer = player->on_ground
        ? PLAYER_COYOTE_TIME
        : maxf(player->coyote_timer - TICK_DT, 0.0f);

    player->jump_buffer_timer = input_was_pressed(input, BUTTON_JUMP)
        ? PLAYER_JUMP_BUFFER_TIME
        : maxf(player->jump_buffer_timer - TICK_DT, 0.0f);

    player->punch_timer = maxf(player->punch_timer - TICK_DT, 0.0f);
    player->throw_timer = maxf(player->throw_timer - TICK_DT, 0.0f);
    player->uppercut_timer = maxf(player->uppercut_timer - TICK_DT, 0.0f);
}

/* Changes the box height while keeping the feet in place. */
static void set_height(Player *player, float height)
{
    player->body.pos.y += player->body.size.y - height;
    player->body.size.y = height;
}

static bool has_headroom(const Player *player, const TileMap *map)
{
    const Rect standing = {
        player->body.pos.x,
        feet_y(player) - PLAYER_HEIGHT,
        PLAYER_WIDTH,
        PLAYER_HEIGHT
    };
    return !tilemap_rect_is_blocked(map, standing);
}

/*
 * Ducking starts on the ground with DOWN held and ends when DOWN is released
 * or Bernie leaves the ground, but only if there is room to stand up.
 */
static void update_ducking(Player *player, const Input *input,
                           const TileMap *map)
{
    const bool wants_duck = player->on_ground &&
                            input_is_held(input, BUTTON_DOWN);

    if (wants_duck && !player->ducking) {
        set_height(player, PLAYER_DUCK_HEIGHT);
        player->ducking = true;
    } else if (!wants_duck && player->ducking && has_headroom(player, map)) {
        set_height(player, PLAYER_HEIGHT);
        player->ducking = false;
    }
}

static void update_facing(Player *player, int dir)
{
    if (dir != 0 && player->punch_timer <= 0.0f) {
        player->facing = (Facing)dir;
    }
}

/* Punching and throwing never stop him: he can keep walking through both. */
static void update_horizontal(Player *player, int dir)
{
    Vec2 *vel = &player->body.vel;
    const bool opposing = dir != 0 && signf(vel->x) == -dir;
    float target = (float)dir * PLAYER_MAX_SPEED;
    float rate;

    if (!player->on_ground) {
        rate = dir == 0 ? PLAYER_AIR_DRAG : PLAYER_AIR_ACCEL;
    } else if (player->ducking) {
        /* Ducked he shuffles at half speed; coming in faster, he slides down. */
        target = (float)dir * PLAYER_DUCK_SPEED;
        if (dir == 0 || fabsf(vel->x) > PLAYER_DUCK_SPEED) {
            rate = PLAYER_DUCK_FRICTION;
        } else {
            rate = opposing ? PLAYER_TURN_DECEL : PLAYER_GROUND_ACCEL;
        }
    } else if (dir == 0) {
        rate = PLAYER_GROUND_FRICTION;
    } else {
        rate = opposing ? PLAYER_TURN_DECEL : PLAYER_GROUND_ACCEL;
    }

    vel->x = approachf(vel->x, target, rate * TICK_DT);
}

/*
 * Jump with a short grace period after leaving a ledge (coyote time) and a
 * short memory of an early press (jump buffer). Releasing the button while
 * rising cuts the jump short, giving variable height.
 */
static void update_jump(Player *player, const Input *input)
{
    Vec2 *vel = &player->body.vel;

    if (player->jump_buffer_timer > 0.0f && player->coyote_timer > 0.0f) {
        vel->y = -PLAYER_JUMP_SPEED;
        player->jumping = true;
        player->on_ground = false;
        player->coyote_timer = 0.0f;
        player->jump_buffer_timer = 0.0f;
    } else if (player->jumping) {
        if (vel->y >= 0.0f) {
            player->jumping = false;
        } else if (!input_is_held(input, BUTTON_JUMP) &&
                   vel->y < -PLAYER_JUMP_CUT_SPEED) {
            vel->y = -PLAYER_JUMP_CUT_SPEED;
        }
    }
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

/* ---- Actions ------------------------------------------------------------ */

bool player_fist_rect(const Player *player, Rect *out)
{
    const float elapsed = PLAYER_PUNCH_DURATION - player->punch_timer;
    if (player->punch_timer <= 0.0f ||
        elapsed < PLAYER_PUNCH_ACTIVE_START ||
        elapsed > PLAYER_PUNCH_ACTIVE_END) {
        return false;
    }

    const Body *body = &player->body;
    const float top = player->ducking ? PLAYER_FIST_TOP_DUCK
                                      : PLAYER_FIST_TOP_STAND;
    out->w = PLAYER_FIST_REACH;
    out->h = PLAYER_FIST_HEIGHT;
    out->y = feet_y(player) - top;
    out->x = player->facing == FACING_RIGHT ? body->pos.x + body->size.x
                                            : body->pos.x - out->w;
    return true;
}

/* Most tiles one hit can break: a fist or a head touches at most four. */
#define MAX_BROKEN_PER_HIT 4

/* Destroys breakable tiles under `area`, sprays their fragments and returns
 * how many broke. */
static int break_tiles(TileMap *map, Rect area, DebrisPool *debris)
{
    TileCell broken[MAX_BROKEN_PER_HIT];
    const int count = tilemap_break_in_rect(map, area, broken,
                                            MAX_BROKEN_PER_HIT);
    for (int i = 0; i < count && i < MAX_BROKEN_PER_HIT; i++) {
        debris_burst_tile(debris, broken[i].col, broken[i].row,
                          broken[i].type);
    }
    return count;
}

/*
 * Cracks open whatever breakable block Bernie just hit with his head. Only a
 * real break counts as an uppercut; bumping a brick is just a bump.
 */
static void bump_head(Player *player, TileMap *map, DebrisPool *debris)
{
    const Body *body = &player->body;
    const Rect above = { body->pos.x, body->pos.y - PLAYER_HEAD_BUMP_REACH,
                         body->size.x, PLAYER_HEAD_BUMP_REACH };
    if (break_tiles(map, above, debris) > 0) {
        player->uppercut_timer = PLAYER_UPPERCUT_HOLD;
    }
}

/*
 * True when the first solid block above Bernie's head, within
 * PLAYER_UPPERCUT_REACH, is a present he would break by jumping into it. A
 * brick in the way means he would hit that instead.
 */
static bool present_overhead(const Player *player, const TileMap *map)
{
    const Body *body = &player->body;
    const int col_lo = tile_first_overlapped(body->pos.x);
    const int col_hi = tile_last_overlapped(body->pos.x + body->size.x);
    const float limit = body->pos.y - PLAYER_UPPERCUT_REACH;

    for (int row = tile_last_overlapped(body->pos.y);
         (float)((row + 1) * TILE_SIZE) >= limit; row--) {
        bool solid = false;
        bool breakable = false;
        for (int col = col_lo; col <= col_hi; col++) {
            const TileType type = tilemap_get(map, col, row);
            solid = solid || tile_type_is_solid(type);
            breakable = breakable || tile_type_is_breakable(type);
        }
        if (solid) {
            return breakable;
        }
    }
    return false;
}

static void try_punch(Player *player, const Input *input, TileMap *map,
                      DebrisPool *debris)
{
    if (input_was_pressed(input, BUTTON_PUNCH) && !is_busy(player)) {
        player->punch_timer = PLAYER_PUNCH_DURATION;
    }

    Rect fist;
    if (player_fist_rect(player, &fist)) {
        break_tiles(map, fist, debris);
    }
}

static void try_throw(Player *player, const Input *input, const TileMap *map,
                      ProjectilePool *projectiles)
{
    if (!input_was_pressed(input, BUTTON_THROW) || is_busy(player) ||
        projectile_pool_flying_count(projectiles) >= PLAYER_MAX_SNOWBALLS) {
        return;
    }

    const Body *body = &player->body;
    const float hand_top = player->ducking ? PLAYER_HAND_TOP_DUCK
                                           : PLAYER_HAND_TOP_STAND;
    const Vec2 origin = {
        player->facing == FACING_RIGHT ? body->pos.x + body->size.x
                                       : body->pos.x - SNOWBALL_SIZE,
        feet_y(player) - hand_top
    };

    if (projectile_spawn(projectiles, map, origin, player->facing)) {
        player->throw_timer = PLAYER_THROW_DURATION;
    }
}

/* ---- Public API --------------------------------------------------------- */

void player_update(Player *player, const Input *input, TileMap *map,
                   ProjectilePool *projectiles, DebrisPool *debris)
{
    const int dir = input_axis_x(input);

    tick_timers(player, input);
    update_ducking(player, input, map);
    update_facing(player, dir);
    update_horizontal(player, dir);
    update_jump(player, input);
    kick_gravity(player, TICK_DT / 2.0f);

    /* Landing is detected by the downward push gravity applies every tick. */
    const Contacts contacts = physics_move(map, &player->body, TICK_DT);
    player->on_ground = contacts.bottom;
    if (contacts.top) {
        bump_head(player, map, debris);
    }
    if (!contacts.bottom) {
        kick_gravity(player, TICK_DT / 2.0f);   /* grounded: velocity stays 0 */
    }
    player->present_overhead = !player->on_ground &&
                               present_overhead(player, map);

    if (player->on_ground) {
        player->walk_distance += fabsf(player->body.vel.x) * TICK_DT;
    } else {
        player->walk_distance = 0.0f;
    }

    try_punch(player, input, map, debris);
    try_throw(player, input, map, projectiles);
}

PlayerPose player_pose(const Player *player)
{
    const bool punching = player->punch_timer > 0.0f;
    const bool throwing = player->throw_timer > 0.0f;
    const bool moving = player->on_ground &&
                        fabsf(player->body.vel.x) > PLAYER_WALK_MIN_SPEED;

    if (player->ducking) {
        if (punching) {
            return moving ? PLAYER_POSE_PUNCH_DUCK_WALK : PLAYER_POSE_PUNCH_DUCK;
        }
        return moving ? PLAYER_POSE_DUCK_WALK : PLAYER_POSE_DUCK;
    }
    if (punching) {
        if (!player->on_ground) {
            return PLAYER_POSE_PUNCH_AIR;
        }
        return moving ? PLAYER_POSE_PUNCH_WALK : PLAYER_POSE_PUNCH;
    }
    if (throwing) {
        return player->on_ground ? PLAYER_POSE_THROW : PLAYER_POSE_THROW_AIR;
    }
    if (!player->on_ground) {
        const bool reaching = player->present_overhead &&
                              player->body.vel.y < 0.0f;
        return reaching || player->uppercut_timer > 0.0f
            ? PLAYER_POSE_UPPERCUT : PLAYER_POSE_JUMP;
    }
    return moving ? PLAYER_POSE_WALK : PLAYER_POSE_IDLE;
}

int player_walk_step(const Player *player)
{
    return (int)(player->walk_distance / PLAYER_WALK_STRIDE_PX) & 3;
}
