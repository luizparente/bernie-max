/*
 * trundler.[ch] - The Tin Soldier Trundlers of the Elf Workshop (see trundler.h).
 */
#include "npc/trundler.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define TRUNDLER_STREAM 0x7121D3E5u
#define TAU_F 6.2831853f

void trundlers_clear(TrundlerField *trundlers)
{
    memset(trundlers, 0, sizeof *trundlers);
}

static bool add_one(TrundlerField *trundlers, Vec2 feet, Facing facing, bool parade, int coat);

bool trundlers_add(TrundlerField *trundlers, Vec2 feet, Facing facing, uint32_t seed)
{
    return add_one(trundlers, feet, facing, false, (int)(rng_hash(seed ^ TRUNDLER_STREAM) % (uint32_t)TRUNDLER_STREET_COATS));
}

bool trundlers_add_parade(TrundlerField *trundlers, Vec2 feet, Facing facing, int coat)
{
    return add_one(trundlers, feet, facing, true, coat);
}

static bool add_one(TrundlerField *trundlers, Vec2 feet, Facing facing, bool parade, int coat)
{
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        Trundler *trundler = &trundlers->items[i];
        if (trundler->active) {
            continue;
        }
        memset(trundler, 0, sizeof *trundler);
        trundler->active = true;
        trundler->state = TRUNDLER_WALKING;
        trundler->facing = (int)facing;
        trundler->coat = coat % TRUNDLER_COATS;
        trundler->parade = parade;
        trundler->body.size = (Vec2){ TRUNDLER_WIDTH, TRUNDLER_HEIGHT };
        trundler->body.pos = (Vec2){ feet.x - TRUNDLER_WIDTH / 2.0f, feet.y - TRUNDLER_HEIGHT };
        trundler->home_x = feet.x;
        trundler->next_step = TRUNDLER_STEP_PX;
        return true;
    }
    return false;
}

Rect trundler_rect(const Trundler *trundler)
{
    return body_rect(&trundler->body);
}

/* ---- Placement ---------------------------------------------------------- */

/* The row of the floor's surface in `col`: its topmost ground or belt, or -1 where there is none (a pit). */
static int street_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND || tilemap_get(map, col, row) == TILE_BELT) {
            return row;
        }
    }
    return -1;
}

/* Flat floor three tiles wide with open air over it. Gives the surface row. */
static bool spot_is_good(const TileMap *map, int col, int *surface)
{
    const int row = street_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -1; dc <= 1; dc++) {
        if (street_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= TRUNDLER_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int trundlers_place(TrundlerField *trundlers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    trundlers_clear(trundlers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ TRUNDLER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, TRUNDLER_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_TRUNDLERS) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (trundlers_add(trundlers, feet, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, TRUNDLER_GAP_MIN_COLS, TRUNDLER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Trundler *trundler)
{
    return trundler->body.pos.y + trundler->body.size.y;
}

static float centre_x(const Trundler *trundler)
{
    return trundler->body.pos.x + trundler->body.size.x / 2.0f;
}

/* Is there floor just past the front edge? False at a ledge. */
static bool floor_ahead(const TileMap *map, const Trundler *trundler)
{
    const Body *body = &trundler->body;
    const float x = trundler->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(trundler) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void walk(Trundler *trundler, const TileMap *map)
{
    if ((centre_x(trundler) - trundler->home_x) * (float)trundler->facing > TRUNDLER_PATROL_RADIUS_PX || !floor_ahead(map, trundler)) {
        trundler->facing = -trundler->facing;
    }
    Body *body = &trundler->body;
    body->vel.x = approachf(body->vel.x, (float)trundler->facing * TRUNDLER_SPEED, TRUNDLER_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        trundler->facing = contacts.left ? 1 : -1;
    }
    trundler->walk_distance += fabsf(body->vel.x) * TICK_DT;
    if (trundler->walk_distance >= trundler->next_step) {
        trundler->next_step += TRUNDLER_STEP_PX;
        trundler->events |= TRUNDLER_EVENT_STEP;
    }
}

static void update_one(Trundler *trundler, const TileMap *map, FlingScreen screen)
{
    trundler->events = 0;
    bool thawed = false;
    if (freeze_tick(&trundler->frozen, &thawed)) {
        return;                                     /* in the ice: nothing moves */
    }
    if (thawed) {
        trundler->events |= TRUNDLER_EVENT_THAWED;
    }
    if (trundler->state == TRUNDLER_WALKING) {
        walk(trundler, map);
    } else {
        trundler->active = fling_step(&trundler->body, &trundler->timer, screen);
    }
}

void trundlers_update(TrundlerField *trundlers, const TileMap *map)
{
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        if (trundlers->items[i].active) {
            update_one(&trundlers->items[i], map, trundlers->screen);
        }
    }
}

static bool can_be_hit(const Trundler *trundler, Rect area)
{
    return trundler->active && trundler->state == TRUNDLER_WALKING && rect_overlaps(trundler_rect(trundler), area);
}

int trundlers_strike(TrundlerField *trundlers, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        Trundler *trundler = &trundlers->items[i];
        if (!can_be_hit(trundler, area)) {
            continue;
        }
        trundler->state = TRUNDLER_FLUNG;
        trundler->timer = 0.0f;
        trundler->frozen = 0.0f;
        trundler->facing = dir < 0 ? -1 : 1;
        trundler->body.vel = fling_launch(centre_x(trundler), trundler->facing, trundlers->screen);
        trundler->events |= TRUNDLER_EVENT_STRUCK;
        count++;
    }
    return count;
}

int trundlers_stomp(TrundlerField *trundlers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        Trundler *trundler = &trundlers->items[i];
        if (!can_be_hit(trundler, area)) {
            continue;
        }
        trundler->state = TRUNDLER_FLUNG;                                  /* thrown at once, as a struck penguin is */
        trundler->timer = 0.0f;
        trundler->frozen = 0.0f;
        trundler->body.vel = fling_launch(centre_x(trundler), trundler->facing, trundlers->screen);
        trundler->events |= TRUNDLER_EVENT_STOMPED;
        count++;
    }
    return count;
}

int trundlers_freeze(TrundlerField *trundlers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        Trundler *trundler = &trundlers->items[i];
        if (can_be_hit(trundler, area) && freeze_start(&trundler->frozen)) {
            trundler->events |= TRUNDLER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int trundlers_touching(const TrundlerField *trundlers, Rect body)
{
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        const Trundler *trundler = &trundlers->items[i];
        if (can_be_hit(trundler, body) && trundler->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int trundlers_count(const TrundlerField *trundlers)
{
    int count = 0;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        count += trundlers->items[i].active ? 1 : 0;
    }
    return count;
}

TrundlerPose trundler_pose(const Trundler *trundler)
{
    TrundlerPose pose = { 0.0f, freeze_amount(trundler->frozen), fmodf(trundler->walk_distance / TRUNDLER_STEP_PX, 1.0f) };
    if (trundler->state == TRUNDLER_FLUNG) {
        pose.lean = 1.0f;                                               /* thrown back, arms out */
    } else if (trundler->frozen <= 0.0f) {
        pose.lean = sinf(trundler->walk_distance * TAU_F / (2.0f * TRUNDLER_STEP_PX));   /* a rock a step */
    }
    return pose;
}
