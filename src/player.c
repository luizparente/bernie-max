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

void player_respawn(Player *player, Vec2 feet)
{
    const Facing facing = player->facing;

    player_init(player, feet);
    player->facing = facing;
    player->invulnerable_timer = RESPAWN_INVULNERABLE_TIME;
}

static float feet_y(const Player *player)
{
    return player->body.pos.y + player->body.size.y;
}

/* True when the tile under the middle of his feet is snow-topped ground. */
static bool standing_on_snow(const Player *player, const TileMap *map)
{
    const Body *body = &player->body;
    const int col = (int)floorf((body->pos.x + body->size.x / 2.0f) /
                                (float)TILE_SIZE);
    const int row = (int)floorf((feet_y(player) + 0.5f) / (float)TILE_SIZE);
    return tilemap_is_snowy(map, col, row);
}

/* ---- Ladders ------------------------------------------------------------ */

static void update_facing(Player *player, int dir);
static void set_height(Player *player, float height);
static bool has_headroom(const Player *player, const TileMap *map);

static int middle_col(const Player *player)
{
    return (int)floorf((player->body.pos.x + player->body.size.x / 2.0f) /
                       (float)TILE_SIZE);
}

/* True (and the column) when a ladder tile is at the middle of his body. */
static bool ladder_at_body(const Player *player, const TileMap *map, int *col)
{
    const int c = middle_col(player);
    const int first = tile_first_overlapped(player->body.pos.y);
    const int last = tile_last_overlapped(feet_y(player));
    for (int row = first; row <= last; row++) {
        if (tilemap_get(map, c, row) == TILE_LADDER) {
            *col = c;
            return true;
        }
    }
    return false;
}

static bool solid_under_middle(const Player *player, const TileMap *map)
{
    const int row = (int)floorf((feet_y(player) + 0.5f) / (float)TILE_SIZE);
    return tilemap_is_solid(map, middle_col(player), row);
}

/*
 * The highest his feet may climb: the bottom edge of the ladder's topmost
 * tile, which is level with the ledge it leads to (the ladder stands one tile
 * above the ledge, as ladders do).
 */
static float ladder_top_feet(const TileMap *map, int col, float feet)
{
    int row = (int)floorf((feet - 0.5f) / (float)TILE_SIZE);
    while (tilemap_get(map, col, row - 1) == TILE_LADDER) {
        row--;
    }
    return (float)((row + 1) * TILE_SIZE);
}

/*
 * Off the ladder, by a jump, a step off at the top, or a shove. The ladder is
 * not grabbed again until he has left it, or let go of Up and Down: with Up
 * still held at the top (to climb out toward a platform) he would otherwise
 * grab it again on the very next tick, and flicker between the two poses.
 */
static void let_go(Player *player)
{
    player->climbing = false;
    player->climb_lock = true;
    player->body.vel = (Vec2){ 0.0f, 0.0f };
}

/*
 * One tick on a ladder. Returns true when the tick is used up (he is, or has
 * just landed from, climbing); false when he is not on one, or has just let go
 * with a hop or a jump and the rest of the tick runs as ever.
 */
static bool update_climb(Player *player, const Input *input,
                         const TileMap *map)
{
    Body *body = &player->body;
    const int dir = input_axis_x(input);
    int col = player->ladder_col;
    bool just_grabbed = false;

    if (!player->climbing) {
        if (player->climb_lock) {
            if (!ladder_at_body(player, map, &col) ||
                (!input_is_held(input, BUTTON_UP) &&
                 !input_is_held(input, BUTTON_DOWN))) {
                player->climb_lock = false;
            } else {
                return false;
            }
        }
        if (player->snow_active || player->punch_timer > 0.0f ||
            player->somersaulting || player->boom_active ||
            player->stagger_timer > 0.0f ||
            !ladder_at_body(player, map, &col)) {
            return false;
        }
        const bool up = input_is_held(input, BUTTON_UP);
        const bool down = input_is_held(input, BUTTON_DOWN) &&
                          !solid_under_middle(player, map);
        if (!up && !down) {
            return false;
        }
        if (player->ducking && has_headroom(player, map)) {
            set_height(player, PLAYER_HEIGHT);
            player->ducking = false;
        }
        player->climbing = true;
        player->ladder_col = col;
        player->on_ground = false;
        player->jumping = false;
        player->coyote_timer = 0.0f;
        player->jump_buffer_timer = 0.0f;           /* the Up key also jumps */
        body->vel = (Vec2){ 0.0f, 0.0f };
        just_grabbed = true;
    }
    if (!ladder_at_body(player, map, &col) || col != player->ladder_col) {
        let_go(player);
        return false;
    }

    update_facing(player, dir);
    const float feet = feet_y(player);
    const float limit = ladder_top_feet(map, col, feet);

    /* Off with a jump (the Space or Z key; the Up key only climbs). */
    if (!just_grabbed && input_was_pressed(input, BUTTON_JUMP) &&
        !input_is_held(input, BUTTON_UP)) {
        let_go(player);
        body->vel = (Vec2){ (float)dir * PLAYER_MAX_SPEED * 0.6f,
                            -PLAYER_JUMP_SPEED * PLAYER_CLIMB_JUMP_SCALE };
        player->jumping = true;
        player->jump_buffer_timer = 0.0f;
        player->coyote_timer = 0.0f;
        return false;
    }
    /* At the top, a press toward a ledge steps off onto it, with a hop. */
    const int ledge_row = (int)floorf(limit / (float)TILE_SIZE);
    if (dir != 0 && !just_grabbed && feet <= limit + PLAYER_CLIMB_MOUNT_REACH &&
        tilemap_is_solid(map, col + dir, ledge_row)) {
        /* Lifted the last few pixels to the platform's height first: stepping off
         * from below it would run him into its side and stop him dead. */
        body->pos.y -= fmaxf(feet - limit, 0.0f);
        let_go(player);
        body->vel = (Vec2){ (float)dir * PLAYER_CLIMB_MOUNT_SPEED,
                            -PLAYER_CLIMB_MOUNT_HOP };
        player->jump_buffer_timer = 0.0f;
        player->coyote_timer = 0.0f;
        return false;
    }

    float vy = 0.0f;
    if (input_is_held(input, BUTTON_UP)) {
        vy = -PLAYER_CLIMB_SPEED;
    } else if (input_is_held(input, BUTTON_DOWN)) {
        vy = PLAYER_CLIMB_DOWN_SPEED;
    }
    if (vy < 0.0f && feet + vy * TICK_DT < limit) {
        vy = (limit - feet) / TICK_DT;              /* stop exactly at the top */
    }

    /* Drawn onto the middle of the ladder. */
    const float target = (float)(col * TILE_SIZE) +
                         ((float)TILE_SIZE - body->size.x) / 2.0f;
    body->pos.x += clampf(target - body->pos.x, -PLAYER_CLIMB_SNAP * TICK_DT,
                          PLAYER_CLIMB_SNAP * TICK_DT);

    const float before = body->pos.y;
    body->vel = (Vec2){ 0.0f, vy };
    const Contacts contacts = physics_move(map, body, TICK_DT);
    body->vel = (Vec2){ 0.0f, 0.0f };
    player->climb_distance += fabsf(body->pos.y - before);

    player->on_snow = false;
    player->present_overhead = false;
    player->walk_distance = 0.0f;
    if (contacts.bottom && vy > 0.0f) {             /* down on the ground: let go */
        player->climbing = false;
        player->on_ground = true;
        player->on_snow = standing_on_snow(player, map);
    }
    return true;
}

bool player_has_sword(const Player *player)
{
    return player->sword_hits > 0;
}

static bool is_busy(const Player *player)
{
    return player->punch_timer > 0.0f || player->snow_active ||
           player->somersaulting || player->boom_active;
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
    player->uppercut_timer = maxf(player->uppercut_timer - TICK_DT, 0.0f);
    player->snow_cooldown = maxf(player->snow_cooldown - TICK_DT, 0.0f);
    player->stagger_timer = maxf(player->stagger_timer - TICK_DT, 0.0f);
    player->invulnerable_timer = maxf(player->invulnerable_timer - TICK_DT, 0.0f);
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
    if (dir != 0 && player->punch_timer <= 0.0f && !player->snow_active &&
        !player->boom_active) {
        player->facing = (Facing)dir;
    }
}

/*
 * Shift only does anything on a snowy surface (ground with an open top, not
 * bricks or presents): there it plants him and scoops snow; elsewhere it is
 * ignored altogether.
 */
static bool snow_key_down(const Player *player, const Input *input)
{
    /* With a sword in hand there is no snow to scoop; Shift throws the sword
     * (a press, not a hold), and he is planted only once that has begun. */
    return !player->throw_airborne &&
           (player->cane_throw ||
            (player->on_snow && !player_has_sword(player) &&
             !player->has_boomerang)) &&
           input_is_held(input, BUTTON_SNOW);
}

/* Braced for a boomerang throw: feet planted until the arm has snapped through. */
static bool boom_planted(const Player *player)
{
    return player->boom_active && !player->throw_airborne &&
           player->boom_time < PLAYER_BOOM_PLANTED_END;
}

/* Top speed on the ground: ducked he is slower, and holding Shift on snow he
 * is planted and cannot walk at all. */
static float ground_speed_limit(const Player *player, const Input *input)
{
    if (snow_key_down(player, input) || boom_planted(player)) {
        return 0.0f;
    }
    return player->ducking ? PLAYER_DUCK_SPEED : PLAYER_MAX_SPEED;
}

/* Punching never stops him: he can keep walking through a punch. */
static void update_horizontal(Player *player, const Input *input, int dir)
{
    Vec2 *vel = &player->body.vel;
    const bool opposing = dir != 0 && signf(vel->x) == -dir;
    float target = (float)dir * PLAYER_MAX_SPEED;
    float rate;

    if (!player->on_ground) {
        rate = dir == 0 ? PLAYER_AIR_DRAG : PLAYER_AIR_ACCEL;
    } else {
        /* Going faster than the limit (a run, then ducking or Shift), he
         * slows down at the ground's friction, ducked with a longer slide;
         * under Shift the limit is zero, so he comes to a stop. */
        const float limit = ground_speed_limit(player, input);
        const float friction = player->ducking ? PLAYER_DUCK_FRICTION
                                               : PLAYER_GROUND_FRICTION;
        target = (float)dir * limit;
        if (opposing) {
            rate = PLAYER_TURN_DECEL;
        } else if (dir == 0 || fabsf(vel->x) > limit) {
            rate = friction;
        } else {
            rate = PLAYER_GROUND_ACCEL;
        }
    }

    vel->x = approachf(vel->x, target, rate * TICK_DT);
}

/*
 * True when he will touch down within the jump-buffer time. A press then is an
 * early press for the next jump (remembered, as always), not a somersault.
 */
static bool landing_imminent(const Player *player, const TileMap *map)
{
    const float vy = player->body.vel.y;
    if (vy <= 0.0f) {
        return false;
    }
    const float t = PLAYER_JUMP_BUFFER_TIME;
    const Rect below = { player->body.pos.x, feet_y(player),
                         player->body.size.x,
                         vy * t + 0.5f * GRAVITY * t * t };
    return tilemap_rect_is_blocked(map, below);
}

/* A second press in the air, once per jump, starts the somersault. */
static bool try_somersault(Player *player, const Input *input,
                           const TileMap *map)
{
    if (!input_was_pressed(input, BUTTON_JUMP) || player->on_ground ||
        player->coyote_timer > 0.0f || player->somersault_used ||
        landing_imminent(player, map)) {
        return false;
    }
    player->somersaulting = true;
    player->somersault_used = true;
    player->jumping = false;
    player->jump_buffer_timer = 0.0f;   /* the press is spent: no jump on landing */
    player->punch_timer = 0.0f;
    return true;
}

/*
 * Jump with a short grace period after leaving a ledge (coyote time) and a
 * short memory of an early press (jump buffer). Releasing the button while
 * rising cuts the jump short, giving variable height. A press in the air
 * (after that grace) is the somersault.
 */
static void update_jump(Player *player, const Input *input, const TileMap *map)
{
    Vec2 *vel = &player->body.vel;

    /* Planted by Shift (on snow) he cannot jump (an early press is not remembered). */
    if (snow_key_down(player, input) || boom_planted(player)) {
        player->jump_buffer_timer = 0.0f;
    }

    if (player->jump_buffer_timer > 0.0f && player->coyote_timer > 0.0f) {
        vel->y = -PLAYER_JUMP_SPEED;
        player->jumping = true;
        player->on_ground = false;
        player->coyote_timer = 0.0f;
        player->jump_buffer_timer = 0.0f;
    } else if (try_somersault(player, input, map)) {
        return;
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
    out->w = player_has_sword(player) ? PLAYER_SWORD_REACH : PLAYER_FIST_REACH;
    out->h = PLAYER_FIST_HEIGHT;
    out->y = feet_y(player) - top;
    out->x = player->facing == FACING_RIGHT ? body->pos.x + body->size.x
                                            : body->pos.x - out->w;
    return true;
}

bool player_stomp_rect(const Player *player, Rect *out)
{
    const float fall = player->body.vel.y * TICK_DT;
    if (!player->somersaulting || fall <= 0.0f) {
        return false;
    }
    *out = (Rect){ player->body.pos.x, feet_y(player), player->body.size.x,
                   fall + PLAYER_SOMERSAULT_REACH };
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

/*
 * A sword wears with every swing that smashes something; the last one breaks
 * the cane itself, in the same shower of pieces a present makes.
 */
static void wear_sword(Player *player, Rect fist, DebrisPool *debris)
{
    if (!player_has_sword(player)) {
        return;
    }
    player->sword_hits--;
    if (player->sword_hits == 0) {
        (void)debris_burst_cane(debris, (Vec2){ fist.x + fist.w / 2.0f,
                                                fist.y + fist.h / 2.0f });
    }
}

/*
 * ---- Items in his hand -----------------------------------------------------------
 * He holds one thing at most. Ducking (Down) in front of an item stuck in the
 * ground takes it; with his hand full that is a swap: what he holds is stuck
 * back in the ground where the other stood, and the other is his. Every kind of
 * item goes through the same three steps, so a new one only has to say what
 * holding it is (`held_item_of`), how it is stuck in the ground (`put_down`) and
 * how it is picked up (`take_up`).
 */
typedef enum ItemKind {
    ITEM_NONE,
    ITEM_CANE,          /* a candy cane, wielded as a sword */
    ITEM_BOOMERANG      /* the golden boomerang, in his hand (not in the air) */
} ItemKind;

/* Where an item stands, and how it looks standing there. */
typedef struct Spot {
    Vec2 base;
    bool flipped;       /* a cane's crook turns left; the boomerang's free arm points left */
    float tilt;
    int hits_left;      /* a cane's wear (0: fresh) */
} Spot;

static ItemKind held_item_of(const Player *player)
{
    if (player_has_sword(player)) {
        return ITEM_CANE;
    }
    return player->has_boomerang ? ITEM_BOOMERANG : ITEM_NONE;
}

/* Sticks what he holds into the ground at `spot` (`avoid`: see canes_plant).
 * False, changing nothing, when there is nowhere to put it. */
static bool put_down(Player *player, ItemKind kind, Spot spot, int avoid,
                     CaneField *canes, BoomerangPickup *item)
{
    switch (kind) {
    case ITEM_CANE:
        if (canes == NULL || canes_plant(canes, spot.base, spot.flipped, spot.tilt,
                                         player->sword_hits, avoid) < 0) {
            return false;
        }
        player->sword_hits = 0;
        return true;
    case ITEM_BOOMERANG:
        if (item == NULL) {
            return false;
        }
        boomerang_pickup_set(item, spot.base, spot.flipped, spot.tilt);
        player->has_boomerang = false;
        memset(&player->boomerang, 0, sizeof player->boomerang);
        player->boom_catch_timer = 0.0f;
        return true;
    case ITEM_NONE:
        break;
    }
    return true;
}

/* Makes `kind` the thing in his hand (his hand is empty). */
static void take_up(Player *player, ItemKind kind, int hits_left)
{
    switch (kind) {
    case ITEM_CANE:
        player->sword_hits = hits_left > 0 ? hits_left : PLAYER_SWORD_HITS;
        break;
    case ITEM_BOOMERANG:
        player->has_boomerang = true;
        memset(&player->boomerang, 0, sizeof player->boomerang);
        break;
    case ITEM_NONE:
        break;
    }
}

/*
 * Ducking in front of an item takes it, swapping it for the one in his hand.
 * The nearer one if he is in front of two. Once per duck (`pickup_lock`): the
 * item he has just put down is right there under him.
 */
static void try_pick_up(Player *player, const Input *input, CaneField *canes,
                        BoomerangPickup *item)
{
    if (!input_is_held(input, BUTTON_DOWN)) {
        player->pickup_lock = false;
    }
    if (player->pickup_lock || !player->ducking ||
        !input_is_held(input, BUTTON_DOWN) || is_busy(player) ||
        (player->has_boomerang && player->boomerang.flying)) {
        return;
    }

    const Rect box = body_rect(&player->body);
    const float middle = box.x + box.w / 2.0f;
    const int cane = canes != NULL ? canes_touching(canes, box) : -1;
    const bool boomerang = item != NULL && boomerang_pickup_touching(item, box);
    if (cane < 0 && !boomerang) {
        return;
    }
    const bool take_boomerang = boomerang &&
        (cane < 0 || fabsf(item->base.x - middle) <
                         fabsf(canes->items[cane].base.x - middle));

    /* Lift it out of the ground, remembering how it stood... */
    const Cane planted = take_boomerang ? (Cane){ 0 } : canes->items[cane];
    Spot spot;
    if (take_boomerang) {
        spot = (Spot){ item->base, item->flipped, item->tilt, 0 };
        item->active = false;
    } else {
        spot = (Spot){ planted.base, planted.hook_left, planted.tilt,
                       planted.hits_left };
        canes_take(canes, cane);
    }

    /* ...stick what is in his hand where it stood... */
    if (!put_down(player, held_item_of(player), spot, take_boomerang ? -1 : cane,
                  canes, item)) {
        if (take_boomerang) {               /* nowhere to put it: nothing happens */
            item->active = true;
        } else {
            canes->items[cane] = planted;
        }
        return;
    }

    /* ...and the other is his. */
    take_up(player, take_boomerang ? ITEM_BOOMERANG : ITEM_CANE, spot.hits_left);
    player->pickup_lock = true;
}

static void try_punch(Player *player, const Input *input, TileMap *map,
                      EnemyField *enemies, DebrisPool *debris)
{
    if (input_was_pressed(input, BUTTON_PUNCH) && !is_busy(player)) {
        player->punch_timer = PLAYER_PUNCH_DURATION;
    }

    /* A swing that smashes a block or throws a penguin is a hit. */
    Rect fist;
    if (player_fist_rect(player, &fist)) {
        int hits = break_tiles(map, fist, debris);
        if (enemies != NULL) {
            hits += enemies_strike(enemies, fist, (int)player->facing);
        }
        if (hits > 0) {
            wear_sword(player, fist, debris);
        }
    }
}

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
        feet_y(player) - PLAYER_SNOW_HAND_TOP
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
        feet_y(player) - PLAYER_SNOW_HAND_TOP + SNOWBALL_SIZE / 2.0f -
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

/* Advances a running cycle by one tick (runs before the facing is chosen, so
 * that a new cycle can start facing the other way). */
static void snow_advance(Player *player, const Input *input, TileMap *map,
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
        if (cane) {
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

/*
 * Shift starts a cycle: with a sword in hand (a fresh press), it throws that;
 * otherwise on a cane he is standing in front of, if there is one (and then no
 * snow is scooped), otherwise on snowy ground.
 */
static void snow_try_start(Player *player, const Input *input,
                           const CaneField *canes,
                           const ProjectilePool *projectiles)
{
    const bool sword = player_has_sword(player);
    const bool wanted = sword ? input_was_pressed(input, BUTTON_SNOW)
                              : input_is_held(input, BUTTON_SNOW);
    if (!wanted || player->has_boomerang || player->ducking || is_busy(player) ||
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

/* A cane thrown in mid-air: its wind-up, swing and follow-through, in the air. */
static PlayerPose cane_air_pose(const Player *player)
{
    if (player->snow_time < PLAYER_SNOW_WIND_END) {
        return PLAYER_POSE_CANE_WIND_AIR;
    }
    return player->snow_thrown ? PLAYER_POSE_THROW_AIR
                               : PLAYER_POSE_CANE_SWING_AIR;
}

static PlayerPose snow_pose(const Player *player)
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
        feet_y(player) - (player->ducking ? PLAYER_BOOM_HAND_DUCK_Y
                                          : PLAYER_BOOM_HAND_Y)
    };
}

bool player_boomerang_in_hand(const Player *player)
{
    return player->has_boomerang && !player->boomerang.flying;
}

static void boom_try_start(Player *player, const Input *input)
{
    if (!player_boomerang_in_hand(player) ||
        !input_was_pressed(input, BUTTON_SNOW) ||
        player->ducking || player->climbing || is_busy(player) ||
        player->stagger_timer > 0.0f) {
        return;
    }
    player->throw_airborne = !player->on_ground;
    player->boom_active = true;
    player->boom_time = 0.0f;
}

/* Advances a running throw by one tick (before the facing is chosen). */
static void boom_advance(Player *player)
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
            feet_y(player) - PLAYER_BOOM_RELEASE_Y
        };
        boomerang_launch(&player->boomerang, origin, (int)player->facing);
    }
    if (player->boom_time >= PLAYER_BOOM_DURATION) {
        player->boom_active = false;
    }
}

/* The same throw in mid-air: no crouch to coil into, and the legs of a jump. */
static PlayerPose boom_air_pose(const Player *player)
{
    if (player->boom_time < PLAYER_BOOM_RELEASE) {
        return PLAYER_POSE_BOOM_WIND_AIR;
    }
    if (player->boom_time < PLAYER_BOOM_SNAP_END) {
        return PLAYER_POSE_BOOM_SNAP_AIR;
    }
    return PLAYER_POSE_BOOM_FOLLOW_AIR;
}

static PlayerPose boom_pose(const Player *player)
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

void player_update_boomerang(Player *player, TileMap *map, EnemyField *enemies,
                             DebrisPool *debris)
{
    player->boom_catch_timer = maxf(player->boom_catch_timer - TICK_DT, 0.0f);
    if (!player->has_boomerang) {
        return;
    }
    boomerang_update(&player->boomerang, player_boomerang_hand(player), map,
                     debris, enemies);
    if (player->boomerang.events & BOOMERANG_EVENT_CAUGHT) {
        player->boom_catch_timer = PLAYER_BOOM_CATCH_TIME;
    }
}

/* ---- Public API --------------------------------------------------------- */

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
                   EnemyField *enemies, ProjectilePool *projectiles,
                   DebrisPool *debris)
{
    const int dir = input_axis_x(input);

    tick_timers(player, input);
    update_ducking(player, input, map);
    if (update_climb(player, input, map)) {
        return;
    }
    try_pick_up(player, input, canes, boomerang_item);
    snow_advance(player, input, map, canes, projectiles, debris);
    boom_advance(player);
    if (!player->snow_active && !player->boom_active) {
        player->throw_airborne = false;     /* that throw is over */
    }
    update_facing(player, dir);
    /* Reeling from a shove he cannot steer: the momentum carries him. */
    update_horizontal(player, input, player->stagger_timer > 0.0f ? 0 : dir);
    update_jump(player, input, map);
    kick_gravity(player, TICK_DT / 2.0f);

    /* A falling somersault smashes what is under it before he would land. */
    Rect stomp;
    if (player_stomp_rect(player, &stomp)) {
        break_tiles(map, stomp, debris);
        if (enemies != NULL) {
            const int toward = player->body.vel.x < 0.0f ? -1
                : (player->body.vel.x > 0.0f ? 1 : (int)player->facing);
            enemies_strike(enemies, stomp, toward);
        }
    }

    /* Landing is detected by the downward push gravity applies every tick. */
    const Contacts contacts = physics_move(map, &player->body, TICK_DT);
    player->on_ground = contacts.bottom;
    if (contacts.top) {
        bump_head(player, map, debris);
    }
    if (!contacts.bottom) {
        kick_gravity(player, TICK_DT / 2.0f);   /* grounded: velocity stays 0 */
    }
    if (player->on_ground) {
        player->somersaulting = false;
        player->somersault_used = false;
    }
    player->on_snow = player->on_ground && standing_on_snow(player, map);
    player->present_overhead = !player->on_ground &&
                               present_overhead(player, map);

    if (player->on_ground) {
        player->walk_distance += fabsf(player->body.vel.x) * TICK_DT;
    } else {
        player->walk_distance = 0.0f;
    }

    try_punch(player, input, map, enemies, debris);
    snow_try_start(player, input, canes, projectiles);
    boom_try_start(player, input);
}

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
        return player->on_ground ? boom_pose(player) : boom_air_pose(player);
    }
    if (player->snow_active) {
        if (player->on_ground) {
            return snow_pose(player);
        }
        if (player->cane_throw) {
            return cane_air_pose(player);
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
        return reaching || player->uppercut_timer > 0.0f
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
