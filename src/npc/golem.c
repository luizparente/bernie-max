/*
 * golem.[ch] - The Stone Golems of Abandoned Mine (see golem.h).
 */
#include "npc/golem.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define GOLEM_STREAM 0x601E3A4Fu
#define TAU_F 6.2831853f

void golems_clear(GolemField *golems)
{
    memset(golems, 0, sizeof *golems);
}

bool golems_add(GolemField *golems, Vec2 feet, Facing facing)
{
    for (int i = 0; i < MAX_GOLEMS; i++) {
        Golem *golem = &golems->items[i];
        if (golem->active) {
            continue;
        }
        memset(golem, 0, sizeof *golem);
        golem->active = true;
        golem->state = GOLEM_WALKING;
        golem->facing = (int)facing;
        golem->body.size = (Vec2){ GOLEM_WIDTH, GOLEM_HEIGHT };
        golem->body.pos = (Vec2){ feet.x - GOLEM_WIDTH / 2.0f, feet.y - GOLEM_HEIGHT };
        golem->home_x = feet.x;
        golem->next_step = GOLEM_STEP_PX;
        return true;
    }
    return false;
}

Rect golem_rect(const Golem *golem)
{
    return body_rect(&golem->body);
}

/* ---- Placement ---------------------------------------------------------- */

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
    for (int dc = -2; dc <= 2; dc++) {
        if (floor_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= 3; up++) {
            if (row - up < CAVE_ROOF_ROWS || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int golems_place(GolemField *golems, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ GOLEM_STREAM ^ (uint32_t)first_col));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, GOLEM_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (golems_add(golems, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, GOLEM_GAP_MIN_COLS, GOLEM_GAP_MAX_COLS) * gap_percent / 100, col, level_first, level_last);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float centre_x(const Golem *golem)
{
    return golem->body.pos.x + golem->body.size.x / 2.0f;
}

static float feet_y(const Golem *golem)
{
    return golem->body.pos.y + golem->body.size.y;
}

static bool floor_ahead(const TileMap *map, const Golem *golem)
{
    const Body *body = &golem->body;
    const float x = golem->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(golem) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void settle(Golem *golem, const TileMap *map)
{
    golem->body.vel.x = 0.0f;
    golem->body.vel.y = minf(golem->body.vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    (void)physics_move(map, &golem->body, TICK_DT);
}

static void walk(Golem *golem, const TileMap *map)
{
    if ((centre_x(golem) - golem->home_x) * (float)golem->facing > GOLEM_PATROL_RADIUS_PX || !floor_ahead(map, golem)) {
        golem->facing = -golem->facing;
    }
    Body *body = &golem->body;
    body->vel.x = approachf(body->vel.x, (float)golem->facing * GOLEM_SPEED, GOLEM_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        golem->facing = contacts.left ? 1 : -1;
    }
    golem->walk_distance += fabsf(body->vel.x) * TICK_DT;
    if (golem->walk_distance >= golem->next_step) {
        golem->next_step += GOLEM_STEP_PX;
        golem->events |= GOLEM_EVENT_STEP;
    }
}

static void enter(Golem *golem, GolemState state)
{
    golem->state = state;
    golem->timer = 0.0f;
}

static void update_one(Golem *golem, const TileMap *map, FlingScreen screen)
{
    golem->events = 0;
    bool thawed = false;
    if (freeze_tick(&golem->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        golem->events |= GOLEM_EVENT_THAWED;
    }
    golem->hurt = maxf(golem->hurt - TICK_DT, 0.0f);
    if (golem->state == GOLEM_FLUNG) {
        golem->active = fling_step(&golem->body, &golem->timer, screen);
        return;
    }
    golem->timer += TICK_DT;
    switch (golem->state) {
    case GOLEM_WALKING:
        walk(golem, map);
        if (golem->timer >= GOLEM_WALK_TIME) {
            enter(golem, GOLEM_PULSING);
            golem->events |= GOLEM_EVENT_PULSE;
        }
        break;
    case GOLEM_PULSING:
        settle(golem, map);
        if (golem->timer >= GOLEM_PULSE_TIME) {
            enter(golem, GOLEM_SLAMMING);
            golem->events |= GOLEM_EVENT_SLAM;
        }
        break;
    case GOLEM_SLAMMING:
        settle(golem, map);
        if (golem->timer >= GOLEM_SLAM_TIME) {
            enter(golem, GOLEM_RECOVERING);
        }
        break;
    case GOLEM_RECOVERING:
    default:
        settle(golem, map);
        if (golem->timer >= GOLEM_RECOVER_TIME) {
            enter(golem, GOLEM_WALKING);
        }
        break;
    }
}

void golems_update(GolemField *golems, const TileMap *map)
{
    for (int i = 0; i < MAX_GOLEMS; i++) {
        if (golems->items[i].active) {
            update_one(&golems->items[i], map, golems->screen);
        }
    }
}

bool golem_shock_rect(const Golem *golem, Rect *box)
{
    if (!golem->active || golem->state != GOLEM_SLAMMING) {
        return false;
    }
    const float reach = GOLEM_SHOCK_REACH_PX * clampf(golem->timer / (GOLEM_SLAM_TIME * 0.5f), 0.3f, 1.0f);      /* the wave runs out */
    *box = (Rect){ centre_x(golem) - reach, feet_y(golem) - GOLEM_SHOCK_HEIGHT_PX, 2.0f * reach, GOLEM_SHOCK_HEIGHT_PX };
    return true;
}

bool golem_is_weak(const Golem *golem)
{
    return golem->active && golem->state == GOLEM_PULSING;
}

int golems_strike(GolemField *golems, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_GOLEMS; i++) {
        Golem *golem = &golems->items[i];
        if (!golem->active || golem->state == GOLEM_FLUNG || !rect_overlaps(golem_rect(golem), area)) {
            continue;
        }
        count++;
        if (!golem_is_weak(golem)) {
            golem->events |= GOLEM_EVENT_CLINK;
            continue;
        }
        golem->hits++;
        golem->hurt = 0.35f;
        if (golem->hits >= GOLEM_HITS) {
            golem->state = GOLEM_FLUNG;
            golem->timer = 0.0f;
            golem->frozen = 0.0f;
            golem->facing = dir < 0 ? -1 : 1;
            golem->body.vel = fling_launch(centre_x(golem), golem->facing, golems->screen);
            golem->events |= GOLEM_EVENT_STRUCK;
        } else {
            enter(golem, GOLEM_SLAMMING);                 /* a good hit breaks the wind-up: it slams at once, and the blow's second may fall to its fist */
            golem->events |= GOLEM_EVENT_HIT | GOLEM_EVENT_SLAM;
        }
    }
    return count;
}

int golems_freeze(GolemField *golems, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_GOLEMS; i++) {
        Golem *golem = &golems->items[i];
        if (golem->active && golem->state != GOLEM_FLUNG && rect_overlaps(golem_rect(golem), area) && freeze_start(&golem->frozen)) {
            golem->events |= GOLEM_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int golems_touching(const GolemField *golems, Rect body)
{
    for (int i = 0; i < MAX_GOLEMS; i++) {
        const Golem *golem = &golems->items[i];
        if (golem->active && golem->state != GOLEM_FLUNG && golem->frozen <= 0.0f && rect_overlaps(golem_rect(golem), body)) {
            return i;
        }
    }
    return -1;
}

int golems_shocking(const GolemField *golems, Rect body)
{
    for (int i = 0; i < MAX_GOLEMS; i++) {
        Rect wave;
        if (golem_shock_rect(&golems->items[i], &wave) && golems->items[i].frozen <= 0.0f && rect_overlaps(wave, body)) {
            return i;
        }
    }
    return -1;
}

int golems_count(const GolemField *golems)
{
    int count = 0;
    for (int i = 0; i < MAX_GOLEMS; i++) {
        count += golems->items[i].active ? 1 : 0;
    }
    return count;
}

GolemPose golem_pose(const Golem *golem)
{
    GolemPose pose = { 0.25f, 0.0f, 0.0f, clampf(golem->hurt / 0.35f, 0.0f, 1.0f), freeze_amount(golem->frozen), golem->state == GOLEM_FLUNG };
    switch (golem->state) {
    case GOLEM_WALKING:
        pose.glow = 0.25f + 0.1f * sinf(golem->timer * 2.4f);
        pose.stride = golem->frozen > 0.0f ? 0.0f : sinf(golem->walk_distance * TAU_F / (2.0f * GOLEM_STEP_PX));
        break;
    case GOLEM_PULSING: {
        const float u = clampf(golem->timer / GOLEM_PULSE_TIME, 0.0f, 1.0f);
        pose.raise = u;
        pose.glow = 0.55f + 0.45f * (0.5f + 0.5f * sinf(golem->timer * 20.0f));         /* three quick pulses and brighter: it is about to slam */
        break;
    }
    case GOLEM_SLAMMING:
        pose.raise = -1.0f;
        pose.glow = 1.0f;
        break;
    case GOLEM_RECOVERING:
        pose.raise = -1.0f + clampf(golem->timer / GOLEM_RECOVER_TIME, 0.0f, 1.0f);
        pose.glow = 0.6f * (1.0f - clampf(golem->timer / GOLEM_RECOVER_TIME, 0.0f, 1.0f)) + 0.25f;
        break;
    case GOLEM_FLUNG:
    default:
        pose.glow = 1.0f;
        pose.raise = 1.0f;
        break;
    }
    return pose;
}
