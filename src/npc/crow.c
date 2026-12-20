/*
 * crow.[ch] - The Horseshoe Crows of Reindeer Stables (see crow.h).
 */
#include "npc/crow.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"
#include "world/level_builder.h"

#define CROW_STREAM 0xC40571E2u
#define FLAP_HZ 9.0f
#define TAU_F 6.2831853f

void crows_clear(CrowField *crows)
{
    memset(crows, 0, sizeof *crows);
}

bool crows_add(CrowField *crows, Vec2 perch, Facing facing)
{
    for (int i = 0; i < MAX_CROWS; i++) {
        Crow *crow = &crows->items[i];
        if (crow->active) {
            continue;
        }
        memset(crow, 0, sizeof *crow);
        crow->active = true;
        crow->state = CROW_PERCHED;
        crow->facing = (int)facing;
        crow->perch = perch;
        crow->body.size = (Vec2){ CROW_WIDTH, CROW_HEIGHT };
        crow->body.pos = (Vec2){ perch.x - CROW_WIDTH / 2.0f, perch.y - CROW_HEIGHT };
        crow->carrying = true;
        crow->timer = CROW_COOLDOWN;
        return true;
    }
    return false;
}

Rect crow_rect(const Crow *crow)
{
    return body_rect(&crow->body);
}

Rect crow_shoe_rect(const Crow *crow)
{
    return (Rect){ crow->shoe.x - CROW_SHOE_SIZE / 2.0f, crow->shoe.y - CROW_SHOE_SIZE / 2.0f, CROW_SHOE_SIZE, CROW_SHOE_SIZE };
}

/* ---- Placement ---------------------------------------------------------- */

/* A perch: the top of a firm tile or a board at least CROW_PERCH_MIN_ROWS_UP rows over the base floor with CROW_AIR_ROWS of open air over it. */
static bool perch_row(const TileMap *map, int col, int *row)
{
    for (int r = 1; r < BASE_SURFACE_ROW - CROW_PERCH_MIN_ROWS_UP + 1; r++) {
        const TileType type = tilemap_get(map, col, r);
        if (type != TILE_EMPTY && type != TILE_LADDER) {
            if (type == TILE_PRESENT || r < CROW_AIR_ROWS + 1) {
                return false;
            }
            for (int up = 1; up <= CROW_AIR_ROWS; up++) {
                if (tilemap_get(map, col, r - up) != TILE_EMPTY) {
                    return false;
                }
            }
            *row = r;
            return true;
        }
    }
    return false;
}

int crows_place(CrowField *crows, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ CROW_STREAM ^ (uint32_t)first_col));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, CROW_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        int row;
        if (!perch_row(map, col, &row) || !perch_row(map, col + 1, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (crows_add(crows, (Vec2){ ((float)col + 1.0f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, CROW_GAP_MIN_COLS, CROW_GAP_MAX_COLS) * gap_percent / 100, col, level_first, level_last);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float centre_x(const Crow *crow)
{
    return crow->body.pos.x + crow->body.size.x / 2.0f;
}

static void place_on(Crow *crow, float x, float y)
{
    crow->body.pos.x = x - crow->body.size.x / 2.0f;
    crow->body.pos.y = y - crow->body.size.y / 2.0f;
}

static void enter(Crow *crow, CrowState state)
{
    crow->state = state;
    crow->timer = 0.0f;
}

static bool he_is_near(const Crow *crow, Rect him)
{
    const float dx = fabsf((him.x + him.w / 2.0f) - crow->perch.x);
    const float below = (him.y + him.h / 2.0f) - crow->perch.y;
    return dx <= CROW_NOTICE_PX && below >= -CROW_PERCH_MIN_ROWS_UP * 2.0f && below <= CROW_NOTICE_BELOW_PX;
}

static void beat(Crow *crow)
{
    crow->flap += TICK_DT;
    crow->flap_clock -= TICK_DT;
    if (crow->flap_clock <= 0.0f) {
        crow->flap_clock = 0.28f;
        crow->events |= CROW_EVENT_FLAP;
    }
}

static void drop_shoe(Crow *crow)
{
    crow->carrying = false;
    crow->shoe_active = true;
    crow->shoe = (Vec2){ centre_x(crow), crow->body.pos.y + crow->body.size.y };
    crow->shoe_vel = (Vec2){ (float)crow->facing * CROW_FLY_SPEED * 0.4f, 0.0f };
    crow->shoe_spin = 0.0f;
    crow->events |= CROW_EVENT_DROP;
}

static void step_shoe(Crow *crow, const TileMap *map)
{
    if (!crow->shoe_active) {
        return;
    }
    crow->shoe_vel.y += CROW_SHOE_GRAVITY * TICK_DT;
    crow->shoe.x += crow->shoe_vel.x * TICK_DT;
    crow->shoe.y += crow->shoe_vel.y * TICK_DT;
    crow->shoe_spin += CROW_SHOE_SPIN_RATE * TICK_DT;
    if (tilemap_rect_is_blocked(map, crow_shoe_rect(crow)) || crow->shoe.y > (float)(map->rows * TILE_SIZE)) {
        crow->shoe_active = false;
        crow->events |= CROW_EVENT_CLANG;
    }
}

static void update_one(Crow *crow, const TileMap *map, FlingScreen screen, Rect him)
{
    crow->events = 0;
    bool thawed = false;
    if (freeze_tick(&crow->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        crow->events |= CROW_EVENT_THAWED;
    }
    step_shoe(crow, map);
    if (crow->state == CROW_FLUNG) {
        crow->active = fling_step(&crow->body, &crow->timer, screen) || crow->shoe_active;
        return;
    }
    crow->timer += TICK_DT;
    switch (crow->state) {
    case CROW_PERCHED:
        if (crow->timer >= CROW_COOLDOWN && he_is_near(crow, him)) {
            crow->facing = (him.x + him.w / 2.0f) < crow->perch.x ? -1 : 1;
            enter(crow, CROW_RUFFLING);
            crow->events |= CROW_EVENT_RUFFLE;
        }
        break;
    case CROW_RUFFLING:
        if (crow->timer >= CROW_RUFFLE_TIME) {
            enter(crow, CROW_FLYING);
            crow->flap = 0.0f;
        }
        break;
    case CROW_FLYING: {
        beat(crow);
        const float target = clampf(him.x + him.w / 2.0f, crow->perch.x - CROW_RANGE_PX, crow->perch.x + CROW_RANGE_PX);
        const float dx = target - centre_x(crow);
        const float step = CROW_FLY_SPEED * TICK_DT;
        const float move = clampf(dx, -step, step);
        crow->facing = dx < 0.0f ? -1 : 1;
        place_on(crow, centre_x(crow) + move, crow->perch.y - CROW_HEIGHT / 2.0f - CROW_LIFT_PX + 2.0f * sinf(crow->flap * 6.0f));
        if (crow->carrying && (fabsf(dx) <= CROW_DROP_ALIGN_PX || crow->timer >= CROW_FLIGHT_MAX_TIME)) {
            drop_shoe(crow);
            enter(crow, CROW_RETURNING);
        } else if (!crow->carrying) {
            enter(crow, CROW_RETURNING);
        }
        break;
    }
    case CROW_RETURNING:
    default: {
        beat(crow);
        const float dx = crow->perch.x - centre_x(crow);
        const float dy = (crow->perch.y - CROW_HEIGHT / 2.0f) - (crow->body.pos.y + crow->body.size.y / 2.0f);
        const float dist = sqrtf(dx * dx + dy * dy);
        const float step = CROW_RETURN_SPEED * TICK_DT;
        if (dist <= step) {
            place_on(crow, crow->perch.x, crow->perch.y - CROW_HEIGHT / 2.0f);
            crow->carrying = true;                            /* it picks up another on the way */
            enter(crow, CROW_PERCHED);
        } else {
            crow->facing = dx < 0.0f ? -1 : 1;
            place_on(crow, centre_x(crow) + dx / dist * step, crow->body.pos.y + crow->body.size.y / 2.0f + dy / dist * step);
        }
        break;
    }
    }
}

void crows_update(CrowField *crows, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_CROWS; i++) {
        if (crows->items[i].active) {
            update_one(&crows->items[i], map, crows->screen, him);
        }
    }
}

int crows_strike(CrowField *crows, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_CROWS; i++) {
        Crow *crow = &crows->items[i];
        if (!crow->active || crow->state == CROW_FLUNG || !rect_overlaps(crow_rect(crow), area)) {
            continue;
        }
        count++;
        crow->state = CROW_FLUNG;
        crow->timer = 0.0f;
        crow->frozen = 0.0f;
        crow->facing = dir < 0 ? -1 : 1;
        crow->body.vel = fling_launch(centre_x(crow), crow->facing, crows->screen);
        crow->events |= CROW_EVENT_STRUCK;
    }
    return count;
}

int crows_freeze(CrowField *crows, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_CROWS; i++) {
        Crow *crow = &crows->items[i];
        if (crow->active && crow->state != CROW_FLUNG && rect_overlaps(crow_rect(crow), area) && freeze_start(&crow->frozen)) {
            crow->events |= CROW_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int crows_touching(const CrowField *crows, Rect body)
{
    for (int i = 0; i < MAX_CROWS; i++) {
        const Crow *crow = &crows->items[i];
        if (crow->active && crow->state != CROW_FLUNG && crow->frozen <= 0.0f && rect_overlaps(crow_rect(crow), body)) {
            return i;
        }
    }
    return -1;
}

int crows_shoe_touching(const CrowField *crows, Rect body)
{
    for (int i = 0; i < MAX_CROWS; i++) {
        const Crow *crow = &crows->items[i];
        if (crow->active && crow->shoe_active && rect_overlaps(crow_shoe_rect(crow), body)) {
            return i;
        }
    }
    return -1;
}

int crows_count(const CrowField *crows)
{
    int count = 0;
    for (int i = 0; i < MAX_CROWS; i++) {
        count += crows->items[i].active ? 1 : 0;
    }
    return count;
}

CrowPose crow_pose(const Crow *crow)
{
    CrowPose pose = { crow->state == CROW_PERCHED || crow->state == CROW_RUFFLING, 0.0f, 0.0f, 0.5f, 0.0f, crow->carrying, freeze_amount(crow->frozen), crow->state == CROW_FLUNG };
    switch (crow->state) {
    case CROW_PERCHED:
        pose.tilt = sinf(crow->timer * 1.3f + crow->perch.x);
        break;
    case CROW_RUFFLING:
        pose.ruffle = clampf(crow->timer / (CROW_RUFFLE_TIME * 0.3f), 0.0f, 1.0f);
        break;
    case CROW_FLYING:
    case CROW_RETURNING:
        pose.wing = 0.5f + 0.5f * sinf(crow->flap * TAU_F * FLAP_HZ / 2.0f);
        pose.lean = crow->state == CROW_RETURNING ? 8.0f : 14.0f;
        break;
    case CROW_FLUNG:
    default:
        pose.wing = 0.0f;
        break;
    }
    return pose;
}
