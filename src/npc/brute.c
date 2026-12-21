/*
 * brute.[ch] - The Stable Hand Brutes of Reindeer Stables (see brute.h).
 */
#include "npc/brute.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define BRUTE_STREAM 0xB2A7E5C1u
#define TAU_F 6.2831853f

void brutes_clear(BruteField *brutes)
{
    memset(brutes, 0, sizeof *brutes);
}

bool brutes_add(BruteField *brutes, Vec2 feet, Facing facing)
{
    for (int i = 0; i < MAX_BRUTES; i++) {
        Brute *brute = &brutes->items[i];
        if (brute->active) {
            continue;
        }
        memset(brute, 0, sizeof *brute);
        brute->active = true;
        brute->state = BRUTE_PLODDING;
        brute->facing = (int)facing;
        brute->body.size = (Vec2){ BRUTE_WIDTH, BRUTE_HEIGHT };
        brute->body.pos = (Vec2){ feet.x - BRUTE_WIDTH / 2.0f, feet.y - BRUTE_HEIGHT };
        brute->home_x = feet.x;
        brute->next_step = BRUTE_STEP_PX;
        brute->timer = BRUTE_COOLDOWN;                  /* ready to wind up the first time he comes near */
        return true;
    }
    return false;
}

Rect brute_rect(const Brute *brute)
{
    return body_rect(&brute->body);
}

int brutes_place(BruteField *brutes, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ BRUTE_STREAM ^ (uint32_t)first_col));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, BRUTE_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        int row;
        if (!bone_walk_spot(map, col, BRUTE_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (brutes_add(brutes, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, BRUTE_GAP_MIN_COLS, BRUTE_GAP_MAX_COLS) * gap_percent / 100, col, level_first, level_last);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float centre_x(const Brute *brute)
{
    return brute->body.pos.x + brute->body.size.x / 2.0f;
}

static float feet_y(const Brute *brute)
{
    return brute->body.pos.y + brute->body.size.y;
}

static bool floor_ahead(const TileMap *map, const Brute *brute)
{
    const Body *body = &brute->body;
    const float x = brute->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(brute) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void settle(Brute *brute, const TileMap *map)
{
    brute->body.vel.x = 0.0f;
    brute->body.vel.y = minf(brute->body.vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    (void)physics_move(map, &brute->body, TICK_DT);
}

static void plod(Brute *brute, const TileMap *map)
{
    if ((centre_x(brute) - brute->home_x) * (float)brute->facing > BRUTE_PATROL_RADIUS_PX || !floor_ahead(map, brute)) {
        brute->facing = -brute->facing;
    }
    Body *body = &brute->body;
    body->vel.x = approachf(body->vel.x, (float)brute->facing * BRUTE_SPEED, BRUTE_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        brute->facing = contacts.left ? 1 : -1;
    }
    brute->walk_distance += fabsf(body->vel.x) * TICK_DT;
    if (brute->walk_distance >= brute->next_step) {
        brute->next_step += BRUTE_STEP_PX;
        brute->events |= BRUTE_EVENT_STEP;
    }
}

static void enter(Brute *brute, BruteState state)
{
    brute->state = state;
    brute->timer = 0.0f;
}

/* Is he within reach of a wind-up: near, about its own level (in front or behind: it turns on him)? */
static bool he_is_near(const Brute *brute, Rect him)
{
    const float dx = (him.x + him.w / 2.0f) - centre_x(brute);
    const float dy = (him.y + him.h) - feet_y(brute);
    return fabsf(dx) <= BRUTE_NOTICE_PX && fabsf(dy) <= BRUTE_NOTICE_LEVEL_PX;
}

static void update_one(Brute *brute, const TileMap *map, FlingScreen screen, Rect him)
{
    brute->events = 0;
    bool thawed = false;
    if (freeze_tick(&brute->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        brute->events |= BRUTE_EVENT_THAWED;
    }
    brute->hurt = maxf(brute->hurt - TICK_DT, 0.0f);
    if (brute->state == BRUTE_FLUNG) {
        brute->active = fling_step(&brute->body, &brute->timer, screen);
        return;
    }
    brute->timer += TICK_DT;
    switch (brute->state) {
    case BRUTE_PLODDING:
        plod(brute, map);
        if (brute->timer >= BRUTE_COOLDOWN && brute->hurt <= 0.0f && he_is_near(brute, him)) {
            brute->facing = (him.x + him.w / 2.0f) < centre_x(brute) ? -1 : 1;      /* it turns on him */
            enter(brute, BRUTE_WINDING_UP);
            brute->events |= BRUTE_EVENT_WINDUP;
        }
        break;
    case BRUTE_WINDING_UP:
        settle(brute, map);
        if (brute->timer >= BRUTE_WINDUP_TIME) {
            enter(brute, BRUTE_SWINGING);
            brute->events |= BRUTE_EVENT_SWING;
        }
        break;
    case BRUTE_SWINGING:
        settle(brute, map);
        if (brute->timer >= BRUTE_SWING_TIME) {
            enter(brute, BRUTE_RECOVERING);
        }
        break;
    case BRUTE_RECOVERING:
    default:
        settle(brute, map);
        if (brute->timer >= BRUTE_RECOVER_TIME) {
            enter(brute, BRUTE_PLODDING);
            brute->timer = 0.0f;
        }
        break;
    }
}

void brutes_update(BruteField *brutes, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_BRUTES; i++) {
        if (brutes->items[i].active) {
            update_one(&brutes->items[i], map, brutes->screen, him);
        }
    }
}

bool brute_hook_rect(const Brute *brute, Rect *box)
{
    if (!brute->active || brute->state != BRUTE_SWINGING) {
        return false;
    }
    const float front = brute->facing > 0 ? brute->body.pos.x + brute->body.size.x : brute->body.pos.x - BRUTE_HOOK_REACH_PX;
    *box = (Rect){ front, feet_y(brute) - BRUTE_HOOK_UP_PX, BRUTE_HOOK_REACH_PX, BRUTE_HOOK_UP_PX };
    return true;
}

int brutes_strike(BruteField *brutes, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_BRUTES; i++) {
        Brute *brute = &brutes->items[i];
        if (!brute->active || brute->state == BRUTE_FLUNG || !rect_overlaps(brute_rect(brute), area)) {
            continue;
        }
        count++;
        brute->hits++;
        brute->hurt = BRUTE_HURT_TIME;
        if (brute->hits >= BRUTE_HITS) {
            brute->state = BRUTE_FLUNG;
            brute->timer = 0.0f;
            brute->frozen = 0.0f;
            brute->facing = dir < 0 ? -1 : 1;
            brute->body.vel = fling_launch(centre_x(brute), brute->facing, brutes->screen);
            brute->events |= BRUTE_EVENT_STRUCK;
        } else {
            enter(brute, BRUTE_RECOVERING);                       /* a blow breaks the wind-up or the swing: it staggers, then pauses */
            brute->events |= BRUTE_EVENT_HIT;
        }
    }
    return count;
}

int brutes_freeze(BruteField *brutes, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_BRUTES; i++) {
        Brute *brute = &brutes->items[i];
        if (brute->active && brute->state != BRUTE_FLUNG && rect_overlaps(brute_rect(brute), area) && freeze_start(&brute->frozen)) {
            brute->events |= BRUTE_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int brutes_touching(const BruteField *brutes, Rect body)
{
    for (int i = 0; i < MAX_BRUTES; i++) {
        const Brute *brute = &brutes->items[i];
        if (brute->active && brute->state != BRUTE_FLUNG && brute->frozen <= 0.0f && rect_overlaps(brute_rect(brute), body)) {
            return i;
        }
    }
    return -1;
}

int brutes_hooking(const BruteField *brutes, Rect body)
{
    for (int i = 0; i < MAX_BRUTES; i++) {
        Rect arc;
        if (brute_hook_rect(&brutes->items[i], &arc) && brutes->items[i].frozen <= 0.0f && rect_overlaps(arc, body)) {
            return i;
        }
    }
    return -1;
}

int brutes_count(const BruteField *brutes)
{
    int count = 0;
    for (int i = 0; i < MAX_BRUTES; i++) {
        count += brutes->items[i].active ? 1 : 0;
    }
    return count;
}

BrutePose brute_pose(const Brute *brute)
{
    BrutePose pose = { 0.0f, -1.0f, 0.0f, clampf(brute->hurt / BRUTE_HURT_TIME, 0.0f, 1.0f), freeze_amount(brute->frozen), brute->state == BRUTE_FLUNG };
    switch (brute->state) {
    case BRUTE_PLODDING:
        pose.stride = brute->frozen > 0.0f ? 0.0f : sinf(brute->walk_distance * TAU_F / (2.0f * BRUTE_STEP_PX));
        break;
    case BRUTE_WINDING_UP:
        pose.whirl = clampf(brute->timer / (BRUTE_WINDUP_TIME * 0.4f), 0.0f, 1.0f);        /* the chain gets up to speed in the first part of the wind-up, then it is all a blur */
        break;
    case BRUTE_SWINGING:
        pose.whirl = 1.0f;
        pose.swing = clampf(brute->timer / BRUTE_SWING_TIME, 0.0f, 1.0f);
        break;
    case BRUTE_RECOVERING:
        pose.swing = 1.0f;                                                                  /* the hook drags on the floor */
        break;
    case BRUTE_FLUNG:
    default:
        pose.whirl = 0.0f;
        break;
    }
    return pose;
}
