/*
 * scarecrow.[ch] - The Straw Scarecrows of Reindeer Stables (see scarecrow.h).
 */
#include "npc/scarecrow.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define SCARECROW_STREAM 0x5C4A3C20u
#define TAU_F 6.2831853f

void scarecrows_clear(ScarecrowField *scarecrows)
{
    memset(scarecrows, 0, sizeof *scarecrows);
}

bool scarecrows_add(ScarecrowField *scarecrows, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        Scarecrow *scarecrow = &scarecrows->items[i];
        if (scarecrow->active) {
            continue;
        }
        memset(scarecrow, 0, sizeof *scarecrow);
        scarecrow->active = true;
        scarecrow->state = SCARECROW_SHUFFLING;
        scarecrow->facing = (int)facing;
        scarecrow->variant = (int)(rng_hash(seed ^ SCARECROW_STREAM) % (uint32_t)SCARECROW_VARIANTS);
        scarecrow->body.size = (Vec2){ SCARECROW_WIDTH, SCARECROW_HEIGHT };
        scarecrow->body.pos = (Vec2){ feet.x - SCARECROW_WIDTH / 2.0f, feet.y - SCARECROW_HEIGHT };
        scarecrow->home_x = feet.x;
        scarecrow->next_step = SCARECROW_STEP_PX;
        scarecrow->timer = SCARECROW_COOLDOWN;
        return true;
    }
    return false;
}

Rect scarecrow_rect(const Scarecrow *scarecrow)
{
    return body_rect(&scarecrow->body);
}

int scarecrows_place(ScarecrowField *scarecrows, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SCARECROW_STREAM ^ (uint32_t)first_col));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, SCARECROW_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        int row;
        if (!bone_walk_spot(map, col, SCARECROW_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (scarecrows_add(scarecrows, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, SCARECROW_GAP_MIN_COLS, SCARECROW_GAP_MAX_COLS) * gap_percent / 100, col, level_first, level_last);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float centre_x(const Scarecrow *scarecrow)
{
    return scarecrow->body.pos.x + scarecrow->body.size.x / 2.0f;
}

static float feet_y(const Scarecrow *scarecrow)
{
    return scarecrow->body.pos.y + scarecrow->body.size.y;
}

static bool floor_ahead(const TileMap *map, const Scarecrow *scarecrow)
{
    const Body *body = &scarecrow->body;
    const float x = scarecrow->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(scarecrow) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void settle(Scarecrow *scarecrow, const TileMap *map)
{
    scarecrow->body.vel.x = 0.0f;
    scarecrow->body.vel.y = minf(scarecrow->body.vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    (void)physics_move(map, &scarecrow->body, TICK_DT);
}

static void shuffle(Scarecrow *scarecrow, const TileMap *map)
{
    if ((centre_x(scarecrow) - scarecrow->home_x) * (float)scarecrow->facing > SCARECROW_PATROL_RADIUS_PX || !floor_ahead(map, scarecrow)) {
        scarecrow->facing = -scarecrow->facing;
    }
    Body *body = &scarecrow->body;
    body->vel.x = approachf(body->vel.x, (float)scarecrow->facing * SCARECROW_SPEED, SCARECROW_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        scarecrow->facing = contacts.left ? 1 : -1;
    }
    scarecrow->walk_distance += fabsf(body->vel.x) * TICK_DT;
    if (scarecrow->walk_distance >= scarecrow->next_step) {
        scarecrow->next_step += SCARECROW_STEP_PX;
        scarecrow->events |= SCARECROW_EVENT_STEP;
    }
}

static void enter(Scarecrow *scarecrow, ScarecrowState state)
{
    scarecrow->state = state;
    scarecrow->timer = 0.0f;
}

/* Is he in front of it, near, about its own level? */
static bool he_is_ahead(const Scarecrow *scarecrow, Rect him)
{
    const float dx = ((him.x + him.w / 2.0f) - centre_x(scarecrow)) * (float)scarecrow->facing;
    const float dy = (him.y + him.h) - feet_y(scarecrow);
    return dx > 0.0f && dx <= SCARECROW_NOTICE_PX && fabsf(dy) <= SCARECROW_NOTICE_LEVEL_PX;
}

static void update_one(Scarecrow *scarecrow, const TileMap *map, FlingScreen screen, Rect him)
{
    scarecrow->events = 0;
    bool thawed = false;
    if (freeze_tick(&scarecrow->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        scarecrow->events |= SCARECROW_EVENT_THAWED;
    }
    if (scarecrow->state == SCARECROW_FLUNG) {
        scarecrow->active = fling_step(&scarecrow->body, &scarecrow->timer, screen);
        return;
    }
    scarecrow->timer += TICK_DT;
    switch (scarecrow->state) {
    case SCARECROW_SHUFFLING:
        shuffle(scarecrow, map);
        if (scarecrow->timer >= SCARECROW_COOLDOWN && he_is_ahead(scarecrow, him)) {
            enter(scarecrow, SCARECROW_RAISING);
            scarecrow->events |= SCARECROW_EVENT_RAISE;
        }
        break;
    case SCARECROW_RAISING:
        settle(scarecrow, map);
        if (scarecrow->timer >= SCARECROW_TELEGRAPH_TIME) {
            enter(scarecrow, SCARECROW_LUNGING);
            scarecrow->events |= SCARECROW_EVENT_LUNGE;
        }
        break;
    case SCARECROW_LUNGING: {
        Body *body = &scarecrow->body;
        body->vel.x = (float)scarecrow->facing * SCARECROW_LUNGE_SPEED;
        body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
        const bool ledge = !floor_ahead(map, scarecrow);
        if (!ledge) {
            (void)physics_move(map, body, TICK_DT);
        } else {
            settle(scarecrow, map);                               /* it never lurches off a ledge */
        }
        if (scarecrow->timer >= SCARECROW_LUNGE_TIME) {
            enter(scarecrow, SCARECROW_RECOVERING);
        }
        break;
    }
    case SCARECROW_RECOVERING:
    default:
        settle(scarecrow, map);
        if (scarecrow->timer >= SCARECROW_RECOVER_TIME) {
            enter(scarecrow, SCARECROW_SHUFFLING);
            scarecrow->timer = 0.0f;
        }
        break;
    }
}

void scarecrows_update(ScarecrowField *scarecrows, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        if (scarecrows->items[i].active) {
            update_one(&scarecrows->items[i], map, scarecrows->screen, him);
        }
    }
}

bool scarecrow_fork_rect(const Scarecrow *scarecrow, Rect *box)
{
    if (!scarecrow->active || scarecrow->state != SCARECROW_LUNGING) {
        return false;
    }
    const float front = scarecrow->facing > 0 ? scarecrow->body.pos.x + scarecrow->body.size.x : scarecrow->body.pos.x - SCARECROW_FORK_REACH_PX;
    *box = (Rect){ front, scarecrow->body.pos.y + scarecrow->body.size.y * 0.35f, SCARECROW_FORK_REACH_PX, scarecrow->body.size.y * 0.45f };
    return true;
}

int scarecrows_strike(ScarecrowField *scarecrows, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        Scarecrow *scarecrow = &scarecrows->items[i];
        if (!scarecrow->active || scarecrow->state == SCARECROW_FLUNG || !rect_overlaps(scarecrow_rect(scarecrow), area)) {
            continue;
        }
        count++;
        scarecrow->state = SCARECROW_FLUNG;
        scarecrow->timer = 0.0f;
        scarecrow->frozen = 0.0f;
        scarecrow->facing = dir < 0 ? -1 : 1;
        scarecrow->body.vel = fling_launch(centre_x(scarecrow), scarecrow->facing, scarecrows->screen);
        scarecrow->events |= SCARECROW_EVENT_STRUCK;
    }
    return count;
}

int scarecrows_freeze(ScarecrowField *scarecrows, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        Scarecrow *scarecrow = &scarecrows->items[i];
        if (scarecrow->active && scarecrow->state != SCARECROW_FLUNG && rect_overlaps(scarecrow_rect(scarecrow), area) && freeze_start(&scarecrow->frozen)) {
            scarecrow->events |= SCARECROW_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int scarecrows_touching(const ScarecrowField *scarecrows, Rect body)
{
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        const Scarecrow *scarecrow = &scarecrows->items[i];
        if (!scarecrow->active || scarecrow->state == SCARECROW_FLUNG || scarecrow->frozen > 0.0f) {
            continue;
        }
        Rect fork;
        if (rect_overlaps(scarecrow_rect(scarecrow), body) || (scarecrow_fork_rect(scarecrow, &fork) && rect_overlaps(fork, body))) {
            return i;
        }
    }
    return -1;
}

int scarecrows_count(const ScarecrowField *scarecrows)
{
    int count = 0;
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        count += scarecrows->items[i].active ? 1 : 0;
    }
    return count;
}

ScarecrowPose scarecrow_pose(const Scarecrow *scarecrow)
{
    ScarecrowPose pose = { 0.0f, 0.0f, 0.0f, freeze_amount(scarecrow->frozen), scarecrow->state == SCARECROW_FLUNG };
    switch (scarecrow->state) {
    case SCARECROW_SHUFFLING:
        pose.stride = scarecrow->frozen > 0.0f ? 0.0f : sinf(scarecrow->walk_distance * TAU_F / (2.0f * SCARECROW_STEP_PX));
        break;
    case SCARECROW_RAISING: {
        const float u = clampf(scarecrow->timer / SCARECROW_TELEGRAPH_TIME, 0.0f, 1.0f);
        pose.raise = u;
        pose.glint = 0.5f + 0.5f * sinf(scarecrow->timer * 30.0f);          /* the tines flash */
        break;
    }
    case SCARECROW_LUNGING:
        pose.raise = -1.0f;
        break;
    case SCARECROW_RECOVERING:
        pose.raise = -1.0f + clampf(scarecrow->timer / SCARECROW_RECOVER_TIME, 0.0f, 1.0f);
        break;
    case SCARECROW_FLUNG:
    default:
        break;
    }
    return pose;
}
