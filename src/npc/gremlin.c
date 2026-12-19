/*
 * gremlin.[ch] - The Coal Gremlins of Abandoned Mine (see gremlin.h).
 */
#include "npc/gremlin.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define GREMLIN_STREAM 0x6C0A1E55u
#define TAU_F 6.2831853f

void gremlins_clear(GremlinField *gremlins)
{
    memset(gremlins, 0, sizeof *gremlins);
}

bool gremlins_add(GremlinField *gremlins, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_GREMLINS; i++) {
        Gremlin *gremlin = &gremlins->items[i];
        if (gremlin->active) {
            continue;
        }
        memset(gremlin, 0, sizeof *gremlin);
        gremlin->active = true;
        gremlin->state = GREMLIN_WALKING;
        gremlin->facing = (int)facing;
        gremlin->build = (int)(rng_hash(seed ^ GREMLIN_STREAM) % 3u);
        gremlin->body.size = (Vec2){ GREMLIN_WIDTH, GREMLIN_HEIGHT };
        gremlin->body.pos = (Vec2){ feet.x - GREMLIN_WIDTH / 2.0f, feet.y - GREMLIN_HEIGHT };
        gremlin->home_x = feet.x;
        gremlin->next_step = GREMLIN_STEP_PX;
        return true;
    }
    return false;
}

Rect gremlin_rect(const Gremlin *gremlin)
{
    return body_rect(&gremlin->body);
}

/* ---- Placement ---------------------------------------------------------- */

/* The row of the floor's surface in `col` (under the roof), or -1 where there is none (a pit). */
static int floor_row(const TileMap *map, int col)
{
    for (int row = CAVE_ROOF_ROWS; row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row)) {
            return row;
        }
    }
    return -1;
}

static bool spot_is_good(const TileMap *map, int col, int *surface)
{
    const int row = floor_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -1; dc <= 1; dc++) {
        if (floor_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= GREMLIN_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int gremlins_place(GremlinField *gremlins, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ GREMLIN_STREAM ^ (uint32_t)first_col));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, GREMLIN_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (gremlins_add(gremlins, feet, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, GREMLIN_GAP_MIN_COLS, GREMLIN_GAP_MAX_COLS) * gap_percent / 100, col, level_first, level_last);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Gremlin *gremlin)
{
    return gremlin->body.pos.y + gremlin->body.size.y;
}

static float centre_x(const Gremlin *gremlin)
{
    return gremlin->body.pos.x + gremlin->body.size.x / 2.0f;
}

static bool floor_ahead(const TileMap *map, const Gremlin *gremlin)
{
    const Body *body = &gremlin->body;
    const float x = gremlin->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(gremlin) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void walk(Gremlin *gremlin, const TileMap *map)
{
    if ((centre_x(gremlin) - gremlin->home_x) * (float)gremlin->facing > GREMLIN_PATROL_RADIUS_PX || !floor_ahead(map, gremlin)) {
        gremlin->facing = -gremlin->facing;
        gremlin->events |= GREMLIN_EVENT_TURNED;
    }
    Body *body = &gremlin->body;
    body->vel.x = approachf(body->vel.x, (float)gremlin->facing * GREMLIN_PATROL_SPEED, GREMLIN_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        gremlin->facing = contacts.left ? 1 : -1;
        gremlin->events |= GREMLIN_EVENT_TURNED;
    }
    gremlin->walk_distance += fabsf(body->vel.x) * TICK_DT;
    if (gremlin->walk_distance >= gremlin->next_step) {
        gremlin->next_step += GREMLIN_STEP_PX;
        gremlin->events |= GREMLIN_EVENT_STEP;
    }
}

static void update_one(Gremlin *gremlin, const TileMap *map, FlingScreen screen)
{
    gremlin->events = 0;
    bool thawed = false;
    if (freeze_tick(&gremlin->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        gremlin->events |= GREMLIN_EVENT_THAWED;
    }
    if (gremlin->state == GREMLIN_WALKING) {
        walk(gremlin, map);
    } else {
        gremlin->active = fling_step(&gremlin->body, &gremlin->timer, screen);
    }
}

void gremlins_update(GremlinField *gremlins, const TileMap *map)
{
    for (int i = 0; i < MAX_GREMLINS; i++) {
        if (gremlins->items[i].active) {
            update_one(&gremlins->items[i], map, gremlins->screen);
        }
    }
}

static bool can_be_hit(const Gremlin *gremlin, Rect area)
{
    return gremlin->active && gremlin->state == GREMLIN_WALKING && rect_overlaps(gremlin_rect(gremlin), area);
}

int gremlins_strike(GremlinField *gremlins, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_GREMLINS; i++) {
        Gremlin *gremlin = &gremlins->items[i];
        if (!can_be_hit(gremlin, area)) {
            continue;
        }
        gremlin->state = GREMLIN_FLUNG;
        gremlin->timer = 0.0f;
        gremlin->frozen = 0.0f;
        gremlin->facing = dir < 0 ? -1 : 1;
        gremlin->body.vel = fling_launch(centre_x(gremlin), gremlin->facing, gremlins->screen);
        gremlin->events |= GREMLIN_EVENT_STRUCK;
        count++;
    }
    return count;
}

int gremlins_freeze(GremlinField *gremlins, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_GREMLINS; i++) {
        Gremlin *gremlin = &gremlins->items[i];
        if (can_be_hit(gremlin, area) && freeze_start(&gremlin->frozen)) {
            gremlin->events |= GREMLIN_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int gremlins_touching(const GremlinField *gremlins, Rect body)
{
    for (int i = 0; i < MAX_GREMLINS; i++) {
        const Gremlin *gremlin = &gremlins->items[i];
        if (can_be_hit(gremlin, body) && gremlin->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int gremlins_count(const GremlinField *gremlins)
{
    int count = 0;
    for (int i = 0; i < MAX_GREMLINS; i++) {
        count += gremlins->items[i].active ? 1 : 0;
    }
    return count;
}

GremlinPose gremlin_pose(const Gremlin *gremlin)
{
    GremlinPose pose = { 0.0f, freeze_amount(gremlin->frozen), gremlin->state == GREMLIN_FLUNG };
    if (!pose.flung && gremlin->frozen <= 0.0f) {
        pose.bob = sinf(gremlin->walk_distance * TAU_F / (2.0f * GREMLIN_STEP_PX));
    }
    return pose;
}
