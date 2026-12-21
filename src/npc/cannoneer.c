/*
 * cannoneer.c - The Frozen Cannoneers of the Icebound Wreck (see cannoneer.h).
 */
#include "npc/cannoneer.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define CANNONEER_STREAM 0xCA220E12u
#define FIRST_DELAY      1.1f       /* the first fuse comes this soon after it has seen him */
#define MIN_FLIGHT_TIME  0.3f
#define MAX_FLIGHT_TIME  1.3f
#define MOUTH_UP_PX      13.0f      /* the cannon's mouth is this far above the feet (the barrel of the cannon art) */

void cannoneers_clear(CannoneerField *cannoneers)
{
    memset(cannoneers, 0, sizeof *cannoneers);
}

bool cannoneers_add(CannoneerField *cannoneers, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        Cannoneer *cannoneer = &cannoneers->items[i];
        if (cannoneer->active) {
            continue;
        }
        memset(cannoneer, 0, sizeof *cannoneer);
        cannoneer->active = true;
        cannoneer->state = CANNONEER_IDLE;
        cannoneer->facing = (int)facing;
        cannoneer->hits_left = CANNONEER_HITS;
        const float spread = (float)(rng_hash(seed ^ CANNONEER_STREAM) % 1000u) / 1000.0f * 2.0f - 1.0f;
        cannoneer->gap = CANNONEER_GAP * (1.0f + spread * (float)CANNONEER_GAP_SPREAD_PERCENT / 100.0f);
        cannoneer->countdown = FIRST_DELAY;
        cannoneer->recoil = CANNONEER_RECOIL_TIME;
        cannoneer->body.size = (Vec2){ CANNONEER_WIDTH, CANNONEER_HEIGHT };
        cannoneer->body.pos = (Vec2){ feet.x - CANNONEER_WIDTH / 2.0f, feet.y - CANNONEER_HEIGHT };
        return true;
    }
    return false;
}

Rect cannoneer_rect(const Cannoneer *cannoneer)
{
    return body_rect(&cannoneer->body);
}

Rect cannonball_rect(const Cannonball *ball)
{
    return (Rect){ ball->pos.x - CANNONBALL_SIZE_PX / 2.0f, ball->pos.y - CANNONBALL_SIZE_PX / 2.0f, CANNONBALL_SIZE_PX, CANNONBALL_SIZE_PX };
}

Vec2 cannoneer_mouth(const Cannoneer *cannoneer)
{
    const float middle = cannoneer->body.pos.x + cannoneer->body.size.x / 2.0f;
    return (Vec2){ middle + (float)cannoneer->facing * (CANNONEER_WIDTH / 2.0f), cannoneer->body.pos.y + cannoneer->body.size.y - MOUTH_UP_PX };
}

/* ---- Placement ---------------------------------------------------------- */

static bool spot_is_good(const TileMap *map, int col, int *surface)
{
    bool brick;
    const int row = bone_top_row(map, col, &brick);
    if (row < 0 || brick) {
        return false;
    }
    for (int dc = -CANNONEER_FLAT_COLS / 2; dc < CANNONEER_FLAT_COLS / 2; dc++) {
        bool other;
        if (bone_top_row(map, col + dc, &other) != row || other) {
            return false;
        }
        for (int up = 1; up <= CANNONEER_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int cannoneers_place(CannoneerField *cannoneers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    cannoneers_clear(cannoneers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ CANNONEER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, CANNONEER_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_CANNONEERS) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 25) ? FACING_RIGHT : FACING_LEFT;       /* mostly aimed down the list (leftward), where he comes from? no: toward him as he climbs */
        const Vec2 feet = { (float)col * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (cannoneers_add(cannoneers, feet, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, CANNONEER_GAP_MIN_COLS, CANNONEER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float centre_x(const Cannoneer *cannoneer)
{
    return cannoneer->body.pos.x + cannoneer->body.size.x / 2.0f;
}

/* Fires one ball from the mouth at `target`: the flight time from the distance, the launch velocity from the ballistic arc. */
static void fire(CannoneerField *field, Cannoneer *cannoneer, Vec2 target)
{
    for (int i = 0; i < MAX_CANNONBALLS; i++) {
        Cannonball *ball = &field->balls[i];
        if (ball->active) {
            continue;
        }
        const Vec2 mouth = cannoneer_mouth(cannoneer);
        const float dx = target.x - mouth.x;
        const float dy = target.y - mouth.y;
        const float flight = clampf(fabsf(dx) / CANNONBALL_SPEED, MIN_FLIGHT_TIME, MAX_FLIGHT_TIME);
        memset(ball, 0, sizeof *ball);
        ball->active = true;
        ball->pos = mouth;
        ball->vel = (Vec2){ dx / flight, (dy - 0.5f * CANNONBALL_GRAVITY * flight * flight) / flight };
        break;
    }
    cannoneer->events |= CANNONEER_EVENT_FIRE;
    cannoneer->recoil = 0.0f;
}

static void update_idle(CannoneerField *field, Cannoneer *cannoneer, Vec2 target)
{
    const float dx = target.x - centre_x(cannoneer);
    const float dy = target.y - (cannoneer->body.pos.y + cannoneer->body.size.y / 2.0f);
    if (fabsf(dx) > CANNONEER_RANGE_PX || fabsf(dy) > CANNONEER_RANGE_PX * 0.6f) {
        cannoneer->countdown = maxf(cannoneer->countdown, FIRST_DELAY);          /* out of range: the clock does not run */
        return;
    }
    cannoneer->facing = dx < 0.0f ? -1 : 1;
    cannoneer->countdown -= TICK_DT;
    if (cannoneer->countdown <= 0.0f) {
        cannoneer->state = CANNONEER_LIGHTING;
        cannoneer->timer = 0.0f;
        cannoneer->events |= CANNONEER_EVENT_LIGHT;
    }
    (void)field;
}

static void update_lighting(CannoneerField *field, Cannoneer *cannoneer, Vec2 target)
{
    cannoneer->timer += TICK_DT;
    if (cannoneer->timer >= CANNONEER_FUSE_TIME) {
        fire(field, cannoneer, target);
        cannoneer->state = CANNONEER_IDLE;
        cannoneer->countdown = cannoneer->gap;
    }
}

/* The shove of the first blow, braking as it slides: stopped at the edge of the deck (it is thrown back, not overboard). */
static float knock_step(const Cannoneer *cannoneer, const TileMap *map)
{
    const float v = cannoneer->body.vel.x;
    const float x = v > 0.0f ? cannoneer->body.pos.x + cannoneer->body.size.x : cannoneer->body.pos.x - 2.0f;
    if (v == 0.0f || !tilemap_rect_is_blocked(map, (Rect){ x, cannoneer->body.pos.y + cannoneer->body.size.y + 1.0f, 2.0f, 2.0f })) {
        return 0.0f;
    }
    return approachf(v, 0.0f, CANNONEER_KNOCK_DRAG * TICK_DT);
}

static void update_stagger(Cannoneer *cannoneer)
{
    cannoneer->timer += TICK_DT;
    if (cannoneer->timer >= CANNONEER_STAGGER_TIME) {
        cannoneer->state = CANNONEER_IDLE;
        cannoneer->countdown = cannoneer->gap * 0.5f;                   /* it takes a while to light the next fuse */
    }
}

static void update_one(CannoneerField *field, Cannoneer *cannoneer, const TileMap *map, Vec2 target)
{
    cannoneer->events = 0;
    cannoneer->clock += TICK_DT;
    cannoneer->recoil = minf(cannoneer->recoil + TICK_DT, CANNONEER_RECOIL_TIME);
    bool thawed = false;
    if (cannoneer->state != CANNONEER_FLUNG && freeze_tick(&cannoneer->frozen, &thawed)) {
        return;                                                         /* in the ice: it does not fire */
    }
    if (thawed) {
        cannoneer->events |= CANNONEER_EVENT_THAWED;
    }
    switch (cannoneer->state) {
    case CANNONEER_IDLE:
        update_idle(field, cannoneer, target);
        break;
    case CANNONEER_LIGHTING:
        update_lighting(field, cannoneer, target);
        break;
    case CANNONEER_STAGGERED:
        update_stagger(cannoneer);
        break;
    case CANNONEER_FLUNG:
    default:
        cannoneer->active = fling_step(&cannoneer->body, &cannoneer->timer, field->screen);
        return;
    }
    cannoneer->body.vel.y = minf(cannoneer->body.vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    cannoneer->body.vel.x = cannoneer->state == CANNONEER_STAGGERED ? knock_step(cannoneer, map) : 0.0f;
    (void)physics_move(map, &cannoneer->body, TICK_DT);                 /* it stands on the deck */
}

static bool ball_hits_world(const Cannonball *ball, const TileMap *map)
{
    return tilemap_is_solid(map, (int)floorf(ball->pos.x / (float)TILE_SIZE), (int)floorf(ball->pos.y / (float)TILE_SIZE));
}

static int update_balls(CannoneerField *field, const TileMap *map, Rect body, const Listing *listing)
{
    int hits = 0;
    for (int i = 0; i < MAX_CANNONBALLS; i++) {
        Cannonball *ball = &field->balls[i];
        if (!ball->active) {
            continue;
        }
        ball->events = 0;
        if (ball->splash > 0.0f) {
            ball->splash += TICK_DT;
            ball->active = ball->splash < CANNONBALL_SPLASH_TIME;
            continue;
        }
        ball->age += TICK_DT;
        ball->vel.y += CANNONBALL_GRAVITY * TICK_DT;
        ball->vel.x += (listing != NULL ? listing_push_at(listing, ball->pos.x) * CANNONBALL_LIST_PULL : 0.0f) * TICK_DT;     /* the list bends its flight */
        ball->pos.x += ball->vel.x * TICK_DT;
        ball->pos.y += ball->vel.y * TICK_DT;
        if (rect_overlaps(cannonball_rect(ball), body)) {
            ball->events |= CANNONBALL_EVENT_HIT;
            ball->splash = TICK_DT;
            hits++;
        } else if (ball_hits_world(ball, map) || ball->age >= CANNONBALL_MAX_AGE || ball->pos.y > tilemap_pixel_height(map)) {
            ball->events |= CANNONBALL_EVENT_BURST;
            ball->splash = TICK_DT;
        }
    }
    return hits;
}

int cannoneers_update(CannoneerField *cannoneers, const TileMap *map, Vec2 target, Rect body, const Listing *listing)
{
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        if (cannoneers->items[i].active) {
            update_one(cannoneers, &cannoneers->items[i], map, target);
        }
    }
    return update_balls(cannoneers, map, body, listing);
}

int cannoneers_strike(CannoneerField *cannoneers, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        Cannoneer *cannoneer = &cannoneers->items[i];
        if (!cannoneer->active || cannoneer->state == CANNONEER_FLUNG || cannoneer->state == CANNONEER_STAGGERED || !rect_overlaps(cannoneer_rect(cannoneer), area)) {
            continue;
        }
        cannoneer->hits_left--;
        cannoneer->frozen = 0.0f;
        cannoneer->timer = 0.0f;
        if (cannoneer->hits_left > 0) {
            cannoneer->state = CANNONEER_STAGGERED;                     /* reeling: the fuse out... */
            cannoneer->body.vel.x = (dir < 0 ? -1.0f : 1.0f) * CANNONEER_KNOCK_SPEED;   /* ...and thrown back a little, away from the blow */
            cannoneer->events |= CANNONEER_EVENT_HURT;
        } else {
            cannoneer->state = CANNONEER_FLUNG;
            cannoneer->body.vel = fling_launch(centre_x(cannoneer), dir < 0 ? -1 : 1, cannoneers->screen);
            cannoneer->events |= CANNONEER_EVENT_STRUCK;
        }
        count++;
    }
    return count;
}

int cannoneers_freeze(CannoneerField *cannoneers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        Cannoneer *cannoneer = &cannoneers->items[i];
        if (cannoneer->active && cannoneer->state != CANNONEER_FLUNG && rect_overlaps(cannoneer_rect(cannoneer), area) && freeze_start(&cannoneer->frozen)) {
            cannoneer->events |= CANNONEER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int cannoneers_touching(const CannoneerField *cannoneers, Rect body)
{
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        const Cannoneer *cannoneer = &cannoneers->items[i];
        if (cannoneer->active && cannoneer->state != CANNONEER_FLUNG && cannoneer->frozen <= 0.0f && rect_overlaps(cannoneer_rect(cannoneer), body)) {
            return i;
        }
    }
    return -1;
}

int cannoneers_count(const CannoneerField *cannoneers)
{
    int count = 0;
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        count += cannoneers->items[i].active ? 1 : 0;
    }
    return count;
}

bool cannoneers_fuse_lit(const CannoneerField *cannoneers)
{
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        if (cannoneers->items[i].active && cannoneers->items[i].state == CANNONEER_LIGHTING) {
            return true;
        }
    }
    return false;
}

int cannoneers_balls_flying(const CannoneerField *cannoneers)
{
    int count = 0;
    for (int i = 0; i < MAX_CANNONBALLS; i++) {
        count += cannoneers->balls[i].active && cannoneers->balls[i].splash <= 0.0f ? 1 : 0;
    }
    return count;
}

CannoneerPose cannoneer_pose(const Cannoneer *cannoneer)
{
    CannoneerPose pose = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, freeze_amount(cannoneer->frozen), cannoneer->hits_left };
    const float since = clampf(cannoneer->recoil / CANNONEER_RECOIL_TIME, 0.0f, 1.0f);           /* 0 at the shot .. 1 settled */
    pose.recoil_px = CANNONEER_RECOIL_PX * (1.0f - since) * (1.0f - since);
    switch (cannoneer->state) {
    case CANNONEER_LIGHTING:
        pose.fuse = clampf(cannoneer->timer / CANNONEER_FUSE_TIME, 0.0f, 1.0f);
        pose.flash = 0.5f + 0.5f * sinf(cannoneer->timer * 46.0f);          /* the flash quickens: a fast strobe */
        break;
    case CANNONEER_STAGGERED:
        pose.stagger = 1.0f - clampf(cannoneer->timer / CANNONEER_STAGGER_TIME, 0.0f, 1.0f);
        break;
    case CANNONEER_IDLE:
        pose.fidget = sinf(cannoneer->clock * 2.4f);
        break;
    case CANNONEER_FLUNG:
    default:
        pose.stagger = 1.0f;
        break;
    }
    return pose;
}
