/*
 * snowling.c - The Bucket-Helm Snowlings of the Snow Fort (see snowling.h).
 */
#include "npc/snowling.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define SNOWLING_STREAM 0x5A0711A6u
#define TAU_F           6.2831853f

void snowlings_clear(SnowlingField *snowlings)
{
    memset(snowlings, 0, sizeof *snowlings);
}

static Snowling *add_one(SnowlingField *snowlings, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        Snowling *snowling = &snowlings->items[i];
        if (snowling->active) {
            continue;
        }
        memset(snowling, 0, sizeof *snowling);
        snowling->active = true;
        snowling->state = SNOWLING_MARCHING;
        snowling->facing = (int)facing;
        snowling->variant = (int)(rng_hash(seed ^ SNOWLING_STREAM) % (uint32_t)SNOWLING_VARIANTS);
        snowling->body.size = (Vec2){ SNOWLING_WIDTH, SNOWLING_HEIGHT };
        snowling->body.pos = (Vec2){ feet.x - SNOWLING_WIDTH / 2.0f, feet.y - SNOWLING_HEIGHT };
        snowling->home_x = feet.x;
        snowling->next_step = SNOWLING_STEP_PX;
        return snowling;
    }
    return NULL;
}

bool snowlings_add(SnowlingField *snowlings, Vec2 feet, Facing facing, uint32_t seed)
{
    return add_one(snowlings, feet, facing, seed) != NULL;
}

Rect snowling_rect(const Snowling *snowling)
{
    return body_rect(&snowling->body);
}

Rect snowling_hurt_rect(const Snowling *snowling)
{
    Rect box = snowling_rect(snowling);
    if (snowling->state == SNOWLING_THRUST) {
        if (snowling->facing > 0) {
            box.w += SNOWLING_JAB_REACH_PX;
        } else {
            box.x -= SNOWLING_JAB_REACH_PX;
            box.w += SNOWLING_JAB_REACH_PX;
        }
    }
    return box;
}

int snowlings_place(SnowlingField *snowlings, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    snowlings_clear(snowlings);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SNOWLING_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, SNOWLING_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_SNOWLINGS) {
        int row;
        if (!bone_walk_spot(map, col, SNOWLING_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (add_one(snowlings, feet, facing, rng_hash(seed + (uint32_t)col)) != NULL) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, SNOWLING_GAP_MIN_COLS, SNOWLING_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Snowling *snowling)
{
    return snowling->body.pos.y + snowling->body.size.y;
}

static float centre_x(const Snowling *snowling)
{
    return snowling->body.pos.x + snowling->body.size.x / 2.0f;
}

/* Is there floor just past the front edge? False at a ledge. */
static bool floor_ahead(const TileMap *map, const Snowling *snowling)
{
    const Body *body = &snowling->body;
    const float x = snowling->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(snowling) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void pause_here(Snowling *snowling)
{
    snowling->state = SNOWLING_PAUSED;
    snowling->timer = 0.0f;
}

static void move(Snowling *snowling, const TileMap *map, float target)
{
    Body *body = &snowling->body;
    body->vel.x = approachf(body->vel.x, target, SNOWLING_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    /* A wall in front stops it; the pause then turns it round, ONCE (it must not be turned here as well). */
    if (snowling->state == SNOWLING_MARCHING && ((contacts.left && snowling->facing < 0) || (contacts.right && snowling->facing > 0))) {
        pause_here(snowling);
    }
}

/* Is he close ahead of it and level with it: the spoon's moment? */
static bool jab_wanted(const Snowling *snowling, Rect him)
{
    const float ahead = ((him.x + him.w / 2.0f) - centre_x(snowling)) * (float)snowling->facing;
    const float level = fabsf((him.y + him.h) - feet_y(snowling));
    return snowling->cooldown <= 0.0f && ahead > 0.0f && ahead <= SNOWLING_JAB_TRIGGER_PX && level <= SNOWLING_JAB_LEVEL_PX;
}

static void march(Snowling *snowling, const TileMap *map, Rect him)
{
    if (jab_wanted(snowling, him)) {
        snowling->state = SNOWLING_WINDUP;                      /* it plants its feet and draws the spoon back */
        snowling->timer = 0.0f;
        snowling->events |= SNOWLING_EVENT_WINDUP;
        return;
    }
    if ((centre_x(snowling) - snowling->home_x) * (float)snowling->facing > SNOWLING_PATROL_PX || !floor_ahead(map, snowling)) {
        pause_here(snowling);                                   /* the end of its patrol, or a ledge: it stops before it turns */
        return;
    }
    move(snowling, map, (float)snowling->facing * SNOWLING_SPEED);
    snowling->walk_distance += fabsf(snowling->body.vel.x) * TICK_DT;
    if (snowling->walk_distance >= snowling->next_step) {
        snowling->next_step += SNOWLING_STEP_PX;
        snowling->events |= SNOWLING_EVENT_STEP;
    }
}

static void rest(Snowling *snowling, const TileMap *map)
{
    move(snowling, map, 0.0f);
    snowling->timer += TICK_DT;
    if (snowling->timer >= SNOWLING_PAUSE_TIME) {
        snowling->facing = -snowling->facing;
        snowling->state = SNOWLING_MARCHING;
    }
}

static void wind_up(Snowling *snowling, const TileMap *map)
{
    move(snowling, map, 0.0f);
    snowling->timer += TICK_DT;
    if (snowling->timer >= SNOWLING_JAB_WINDUP) {
        snowling->state = SNOWLING_THRUST;
        snowling->timer = 0.0f;
        snowling->events |= SNOWLING_EVENT_THRUST;
    }
}

static void thrust(Snowling *snowling, const TileMap *map)
{
    move(snowling, map, 0.0f);
    snowling->timer += TICK_DT;
    if (snowling->timer >= SNOWLING_JAB_THRUST) {
        snowling->state = SNOWLING_MARCHING;
        snowling->cooldown = SNOWLING_JAB_COOLDOWN;
    }
}

static void update_one(Snowling *snowling, const TileMap *map, FlingScreen screen, Rect him)
{
    snowling->events = 0;
    bool thawed = false;
    if (snowling->state != SNOWLING_FLUNG && freeze_tick(&snowling->frozen, &thawed)) {
        return;                                                 /* in the ice: nothing moves */
    }
    if (thawed) {
        snowling->events |= SNOWLING_EVENT_THAWED;
    }
    snowling->cooldown = maxf(snowling->cooldown - TICK_DT, 0.0f);
    switch (snowling->state) {
    case SNOWLING_MARCHING:
        march(snowling, map, him);
        break;
    case SNOWLING_PAUSED:
        rest(snowling, map);
        break;
    case SNOWLING_WINDUP:
        wind_up(snowling, map);
        break;
    case SNOWLING_THRUST:
        thrust(snowling, map);
        break;
    case SNOWLING_FLUNG:
    default:
        snowling->active = fling_step(&snowling->body, &snowling->timer, screen);
        break;
    }
}

void snowlings_update(SnowlingField *snowlings, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        if (snowlings->items[i].active) {
            update_one(&snowlings->items[i], map, snowlings->screen, him);
        }
    }
}

static bool can_be_hit(const Snowling *snowling, Rect area)
{
    return snowling->active && snowling->state != SNOWLING_FLUNG && rect_overlaps(snowling_rect(snowling), area);
}

int snowlings_strike(SnowlingField *snowlings, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        Snowling *snowling = &snowlings->items[i];
        if (!can_be_hit(snowling, area)) {
            continue;
        }
        snowling->state = SNOWLING_FLUNG;
        snowling->timer = 0.0f;
        snowling->frozen = 0.0f;
        snowling->facing = dir < 0 ? -1 : 1;
        snowling->body.vel = fling_launch(centre_x(snowling), snowling->facing, snowlings->screen);
        snowling->events |= SNOWLING_EVENT_STRUCK;
        count++;
    }
    return count;
}

int snowlings_freeze(SnowlingField *snowlings, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        Snowling *snowling = &snowlings->items[i];
        if (can_be_hit(snowling, area) && freeze_start(&snowling->frozen)) {
            snowling->events |= SNOWLING_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int snowlings_touching(const SnowlingField *snowlings, Rect body)
{
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        const Snowling *snowling = &snowlings->items[i];
        if (snowling->active && snowling->state != SNOWLING_FLUNG && snowling->frozen <= 0.0f && rect_overlaps(snowling_hurt_rect(snowling), body)) {
            return i;
        }
    }
    return -1;
}

int snowlings_count(const SnowlingField *snowlings)
{
    int count = 0;
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        count += snowlings->items[i].active ? 1 : 0;
    }
    return count;
}

SnowlingPose snowling_pose(const Snowling *snowling)
{
    SnowlingPose pose = { 0.0f, 0.0f, 0.0f, 0.0f, freeze_amount(snowling->frozen) };
    if (snowling->frozen > 0.0f) {
        return pose;
    }
    switch (snowling->state) {
    case SNOWLING_PAUSED:
        pose.rattle = sinf(snowling->timer * 60.0f) * clampf(1.0f - snowling->timer / SNOWLING_PAUSE_TIME, 0.0f, 1.0f);      /* the bucket rattles, and settles */
        break;
    case SNOWLING_WINDUP:
        pose.jab = clampf(snowling->timer / SNOWLING_JAB_WINDUP, 0.0f, 1.0f);
        break;
    case SNOWLING_THRUST:
        pose.jab = 1.0f;
        pose.thrust = clampf(snowling->timer / (SNOWLING_JAB_THRUST * 0.5f), 0.0f, 1.0f);
        break;
    case SNOWLING_FLUNG:
        pose.legs = 1.0f;                                                       /* thrown: legs wide */
        break;
    case SNOWLING_MARCHING:
    default:
        pose.legs = sinf(snowling->walk_distance * TAU_F / (2.0f * SNOWLING_STEP_PX));
        pose.rattle = (snowling->events & SNOWLING_EVENT_STEP) ? 1.0f : 0.0f;   /* the bucket jolts on each step */
        break;
    }
    return pose;
}
