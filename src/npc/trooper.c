/*
 * trooper.c - The Frost Penguin Troopers of Arctic Falls (see trooper.h).
 */
#include "npc/trooper.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define TROOPER_STREAM 0x7200BE25u
#define TROOPER_VARIANTS 3

void troopers_clear(TrooperField *troopers)
{
    memset(troopers, 0, sizeof *troopers);
}

bool troopers_add(TrooperField *troopers, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_TROOPERS; i++) {
        Trooper *trooper = &troopers->items[i];
        if (trooper->active) {
            continue;
        }
        memset(trooper, 0, sizeof *trooper);
        trooper->active = true;
        trooper->state = TROOPER_MARCHING;
        trooper->facing = (int)facing;
        trooper->variant = (int)(rng_hash(seed ^ TROOPER_STREAM) % (uint32_t)TROOPER_VARIANTS);
        trooper->body.size = (Vec2){ TROOPER_WIDTH, TROOPER_HEIGHT };
        trooper->body.pos = (Vec2){ feet.x - TROOPER_WIDTH / 2.0f, feet.y - TROOPER_HEIGHT };
        trooper->home_x = feet.x;
        trooper->next_step = TROOPER_STEP_PX;
        return true;
    }
    return false;
}

Rect trooper_rect(const Trooper *trooper)
{
    return body_rect(&trooper->body);
}

int troopers_place(TrooperField *troopers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    troopers_clear(troopers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ TROOPER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, TROOPER_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_TROOPERS) {
        int row;
        if (!bone_walk_spot(map, col, TROOPER_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (troopers_add(troopers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, TROOPER_GAP_MIN_COLS, TROOPER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

static float centre_x(const Trooper *trooper)
{
    return trooper->body.pos.x + trooper->body.size.x / 2.0f;
}

static float feet_y(const Trooper *trooper)
{
    return trooper->body.pos.y + trooper->body.size.y;
}

static bool floor_ahead(const TileMap *map, const Trooper *trooper)
{
    const Body *body = &trooper->body;
    const float x = trooper->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    return tilemap_rect_is_blocked(map, (Rect){ x, feet_y(trooper) + 1.0f, 2.0f, 2.0f });
}

/* Moves toward `target` px/s, with gravity; true if a wall stopped it going the way it faces. */
static bool move(Trooper *trooper, const TileMap *map, float target, float accel)
{
    Body *body = &trooper->body;
    body->vel.x = approachf(body->vel.x, target, accel * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    return (contacts.left && trooper->facing < 0) || (contacts.right && trooper->facing > 0);
}

static bool sees(const Trooper *trooper, Rect him)
{
    const float across = (him.x + him.w / 2.0f) - centre_x(trooper);
    return fabsf(across) <= TROOPER_SIGHT_PX && fabsf((him.y + him.h) - feet_y(trooper)) <= TROOPER_SIGHT_UP_PX;
}

static void march(Trooper *trooper, const TileMap *map, Rect him)
{
    if (sees(trooper, him)) {
        trooper->facing = (him.x + him.w / 2.0f) < centre_x(trooper) ? -1 : 1;
        trooper->state = TROOPER_LEANING;
        trooper->timer = 0.0f;
        trooper->events |= TROOPER_EVENT_LEAN;
        return;
    }
    if ((centre_x(trooper) - trooper->home_x) * (float)trooper->facing > TROOPER_PATROL_PX || !floor_ahead(map, trooper)) {
        trooper->facing = -trooper->facing;
    }
    if (move(trooper, map, (float)trooper->facing * TROOPER_SPEED, TROOPER_ACCEL)) {
        trooper->facing = -trooper->facing;
    }
    trooper->walk_distance += fabsf(trooper->body.vel.x) * TICK_DT;
    if (trooper->walk_distance >= trooper->next_step) {
        trooper->next_step += TROOPER_STEP_PX;
        trooper->events |= TROOPER_EVENT_STEP;
    }
}

static void lean(Trooper *trooper, const TileMap *map)
{
    (void)move(trooper, map, 0.0f, TROOPER_SLIDE_ACCEL);
    trooper->timer += TICK_DT;
    if (trooper->timer >= TROOPER_LEAN_TIME) {
        trooper->state = TROOPER_SLIDING;
        trooper->timer = 0.0f;
        trooper->events |= TROOPER_EVENT_SLIDE;
    }
}

static void slide(Trooper *trooper, const TileMap *map)
{
    const bool wall = move(trooper, map, (float)trooper->facing * TROOPER_SLIDE_SPEED, TROOPER_SLIDE_ACCEL);
    trooper->timer += TICK_DT;
    if (wall || !floor_ahead(map, trooper) || trooper->timer >= TROOPER_SLIDE_TIME) {
        trooper->state = TROOPER_DIZZY;
        trooper->timer = 0.0f;
        trooper->body.vel.x = 0.0f;
        trooper->events |= TROOPER_EVENT_DIZZY;
    }
}

static void wobble(Trooper *trooper, const TileMap *map)
{
    (void)move(trooper, map, 0.0f, TROOPER_SLIDE_ACCEL);
    trooper->timer += TICK_DT;
    if (trooper->timer >= TROOPER_DIZZY_TIME) {
        trooper->state = TROOPER_MARCHING;
        trooper->home_x = centre_x(trooper);              /* it patrols about where it stopped */
        trooper->facing = -trooper->facing;
    }
}

static void update_one(Trooper *trooper, const TileMap *map, FlingScreen screen, Rect him)
{
    trooper->events = 0;
    bool thawed = false;
    if (trooper->state != TROOPER_FLUNG && freeze_tick(&trooper->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        trooper->events |= TROOPER_EVENT_THAWED;
    }
    switch (trooper->state) {
    case TROOPER_MARCHING:
        march(trooper, map, him);
        break;
    case TROOPER_LEANING:
        lean(trooper, map);
        break;
    case TROOPER_SLIDING:
        slide(trooper, map);
        break;
    case TROOPER_DIZZY:
        wobble(trooper, map);
        break;
    case TROOPER_FLUNG:
    default:
        trooper->active = fling_step(&trooper->body, &trooper->timer, screen);
        break;
    }
}

void troopers_update(TrooperField *troopers, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_TROOPERS; i++) {
        if (troopers->items[i].active) {
            update_one(&troopers->items[i], map, troopers->screen, him);
        }
    }
}

static bool can_be_hit(const Trooper *trooper, Rect area)
{
    return trooper->active && trooper->state != TROOPER_FLUNG && rect_overlaps(trooper_rect(trooper), area);
}

int troopers_strike(TrooperField *troopers, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_TROOPERS; i++) {
        Trooper *trooper = &troopers->items[i];
        if (!can_be_hit(trooper, area)) {
            continue;
        }
        trooper->state = TROOPER_FLUNG;
        trooper->timer = 0.0f;
        trooper->frozen = 0.0f;
        trooper->facing = dir < 0 ? -1 : 1;
        trooper->body.vel = fling_launch(centre_x(trooper), trooper->facing, troopers->screen);
        trooper->events |= TROOPER_EVENT_STRUCK;
        count++;
    }
    return count;
}

int troopers_freeze(TrooperField *troopers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_TROOPERS; i++) {
        Trooper *trooper = &troopers->items[i];
        if (can_be_hit(trooper, area) && freeze_start(&trooper->frozen)) {
            trooper->events |= TROOPER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int troopers_touching(const TrooperField *troopers, Rect body)
{
    for (int i = 0; i < MAX_TROOPERS; i++) {
        const Trooper *trooper = &troopers->items[i];
        if (can_be_hit(trooper, body) && trooper->state != TROOPER_DIZZY && trooper->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int troopers_count(const TrooperField *troopers)
{
    int count = 0;
    for (int i = 0; i < MAX_TROOPERS; i++) {
        count += troopers->items[i].active ? 1 : 0;
    }
    return count;
}

TrooperPose trooper_pose(const Trooper *trooper)
{
    TrooperPose pose = { 0.0f, 0.0f, 0.0f, freeze_amount(trooper->frozen), false };
    switch (trooper->state) {
    case TROOPER_LEANING:
        pose.lean = clampf(trooper->timer / TROOPER_LEAN_TIME, 0.0f, 1.0f);
        break;
    case TROOPER_SLIDING:
        pose.lean = 1.0f;
        pose.sliding = true;
        break;
    case TROOPER_DIZZY:
        pose.dizzy = 1.0f;
        break;
    case TROOPER_FLUNG:
        pose.legs = 1.0f;
        break;
    case TROOPER_MARCHING:
    default:
        if (trooper->frozen <= 0.0f) {
            pose.legs = sinf(trooper->walk_distance * 6.2831853f / (2.0f * TROOPER_STEP_PX));
        }
        break;
    }
    return pose;
}
