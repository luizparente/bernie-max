/*
 * grunt.[ch] - The Gumdrop Grunts of Gingerbread Village (see grunt.h).
 */
#include "npc/grunt.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define GRUNT_STREAM 0x6A0DD0B1u
#define TAU_F 6.2831853f

void grunts_clear(GruntField *grunts)
{
    memset(grunts, 0, sizeof *grunts);
}

bool grunts_add(GruntField *grunts, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_GRUNTS; i++) {
        Grunt *grunt = &grunts->items[i];
        if (grunt->active) {
            continue;
        }
        memset(grunt, 0, sizeof *grunt);
        grunt->active = true;
        grunt->state = GRUNT_WALKING;
        grunt->facing = (int)facing;
        grunt->colour = (int)(rng_hash(seed ^ GRUNT_STREAM) % (uint32_t)GRUNT_COLOURS);
        grunt->body.size = (Vec2){ GRUNT_WIDTH, GRUNT_HEIGHT };
        grunt->body.pos = (Vec2){ feet.x - GRUNT_WIDTH / 2.0f, feet.y - GRUNT_HEIGHT };
        grunt->home_x = feet.x;
        grunt->next_step = GRUNT_STEP_PX;
        return true;
    }
    return false;
}

Rect grunt_rect(const Grunt *grunt)
{
    return body_rect(&grunt->body);
}

/* ---- Placement ---------------------------------------------------------- */

/* The row of the street's surface in `col`: its topmost ground (a roof of bricks over it, as in the underpass, does not matter), or -1 where there is none (a pit). */
static int street_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

/* Flat ground three tiles wide with open air over it. Gives the surface row. */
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
        for (int up = 1; up <= GRUNT_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int grunts_place(GruntField *grunts, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    grunts_clear(grunts);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ GRUNT_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, GRUNT_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_GRUNTS) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (grunts_add(grunts, feet, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, GRUNT_GAP_MIN_COLS, GRUNT_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Grunt *grunt)
{
    return grunt->body.pos.y + grunt->body.size.y;
}

static float centre_x(const Grunt *grunt)
{
    return grunt->body.pos.x + grunt->body.size.x / 2.0f;
}

/* Is there floor just past the front edge? False at a ledge. */
static bool floor_ahead(const TileMap *map, const Grunt *grunt)
{
    const Body *body = &grunt->body;
    const float x = grunt->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(grunt) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void walk(Grunt *grunt, const TileMap *map)
{
    if ((centre_x(grunt) - grunt->home_x) * (float)grunt->facing > GRUNT_PATROL_RADIUS_PX || !floor_ahead(map, grunt)) {
        grunt->facing = -grunt->facing;
    }
    Body *body = &grunt->body;
    body->vel.x = approachf(body->vel.x, (float)grunt->facing * GRUNT_PATROL_SPEED, GRUNT_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        grunt->facing = contacts.left ? 1 : -1;
    }
    grunt->walk_distance += fabsf(body->vel.x) * TICK_DT;
    if (grunt->walk_distance >= grunt->next_step) {
        grunt->next_step += GRUNT_STEP_PX;
        grunt->events |= GRUNT_EVENT_STEP;
    }
}

static void fling(Grunt *grunt)
{
    grunt->timer += TICK_DT;
    grunt->body.vel.y = minf(grunt->body.vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    grunt->body.pos.x += grunt->body.vel.x * TICK_DT;
    grunt->body.pos.y += grunt->body.vel.y * TICK_DT;
    grunt->active = grunt->timer < GRUNT_FLING_TIME;
}

static void update_one(Grunt *grunt, const TileMap *map)
{
    grunt->events = 0;
    bool thawed = false;
    if (freeze_tick(&grunt->frozen, &thawed)) {
        return;                                     /* in the ice: nothing moves */
    }
    if (thawed) {
        grunt->events |= GRUNT_EVENT_THAWED;
    }
    if (grunt->state == GRUNT_WALKING) {
        walk(grunt, map);
    } else if (grunt->state == GRUNT_FLUNG) {
        fling(grunt);
    } else {
        grunt->timer += TICK_DT;
        grunt->active = grunt->timer < GRUNT_SQUASH_TIME;
    }
}

void grunts_update(GruntField *grunts, const TileMap *map)
{
    for (int i = 0; i < MAX_GRUNTS; i++) {
        if (grunts->items[i].active) {
            update_one(&grunts->items[i], map);
        }
    }
}

static bool can_be_hit(const Grunt *grunt, Rect area)
{
    return grunt->active && grunt->state == GRUNT_WALKING && rect_overlaps(grunt_rect(grunt), area);
}

int grunts_strike(GruntField *grunts, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_GRUNTS; i++) {
        Grunt *grunt = &grunts->items[i];
        if (!can_be_hit(grunt, area)) {
            continue;
        }
        grunt->state = GRUNT_FLUNG;
        grunt->timer = 0.0f;
        grunt->frozen = 0.0f;
        grunt->facing = dir < 0 ? -1 : 1;
        grunt->body.vel = (Vec2){ (float)grunt->facing * GRUNT_FLING_SPEED_X, GRUNT_FLING_SPEED_Y };
        grunt->events |= GRUNT_EVENT_STRUCK;
        count++;
    }
    return count;
}

int grunts_stomp(GruntField *grunts, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_GRUNTS; i++) {
        Grunt *grunt = &grunts->items[i];
        if (!can_be_hit(grunt, area)) {
            continue;
        }
        grunt->state = GRUNT_SQUASHED;
        grunt->timer = 0.0f;
        grunt->frozen = 0.0f;
        grunt->body.vel = (Vec2){ 0.0f, 0.0f };
        grunt->events |= GRUNT_EVENT_STOMPED;
        count++;
    }
    return count;
}

int grunts_freeze(GruntField *grunts, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_GRUNTS; i++) {
        Grunt *grunt = &grunts->items[i];
        if (can_be_hit(grunt, area) && freeze_start(&grunt->frozen)) {
            grunt->events |= GRUNT_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int grunts_touching(const GruntField *grunts, Rect body)
{
    for (int i = 0; i < MAX_GRUNTS; i++) {
        const Grunt *grunt = &grunts->items[i];
        if (can_be_hit(grunt, body) && grunt->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int grunts_count(const GruntField *grunts)
{
    int count = 0;
    for (int i = 0; i < MAX_GRUNTS; i++) {
        count += grunts->items[i].active ? 1 : 0;
    }
    return count;
}

GruntPose grunt_pose(const Grunt *grunt)
{
    GruntPose pose = { 0.0f, 0.0f, freeze_amount(grunt->frozen) };
    if (grunt->state == GRUNT_SQUASHED) {
        pose.flat = clampf(grunt->timer / 0.08f, 0.0f, 1.0f);       /* it flattens in a few frames and lies there */
    } else if (grunt->state == GRUNT_FLUNG) {
        pose.stretch = 1.0f;                                         /* stretched out as it flies */
    } else if (grunt->frozen <= 0.0f) {
        pose.stretch = sinf(grunt->walk_distance * TAU_F / (2.0f * GRUNT_STEP_PX));   /* one bounce a step */
    }
    return pose;
}
