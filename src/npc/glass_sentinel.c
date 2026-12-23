/*
 * glass_sentinel.c - The Glass Sentinels (see glass_sentinel.h).
 */
#include "npc/glass_sentinel.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define STRIDE_PX      6.0f         /* px marched per drawing: slow and heavy */
#define PLANT_SECONDS  0.175f       /* each drawing of the plant (four: 0.7 s)... */
#define STAMP_SECONDS  0.09f        /* ...of the stamp... */
#define IDLE_SECONDS   0.45f        /* ...of the idle glow... */
#define HIT_SECONDS    0.12f        /* ...and of the blow */
#define SENTINEL_STREAM 0x5E47A55u
#define SENTINEL_ACCEL  200.0f
#define AIR_ROWS        5
#define RIPPLE_H        6.0f        /* the cracks stand this high off the floor */

void glass_sentinels_clear(GlassSentinelField *field)
{
    if (field != NULL) {
        memset(field->items, 0, sizeof field->items);
    }
}

bool glass_sentinels_add(GlassSentinelField *field, Vec2 feet, Facing facing)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        GlassSentinel *g = &field->items[i];
        if (!g->active) {
            *g = (GlassSentinel){ .active = true, .state = SENTINEL_MARCHING, .facing = (int)facing, .hits_left = SENTINEL_HITS };
            g->body.size = (Vec2){ SENTINEL_WIDTH, SENTINEL_HEIGHT };
            g->body.pos = (Vec2){ feet.x - SENTINEL_WIDTH / 2.0f, feet.y - SENTINEL_HEIGHT };
            g->home_x = feet.x;
            g->next_step = SENTINEL_STEP_PX;
            return true;
        }
    }
    return false;
}

int glass_sentinels_place(GlassSentinelField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SENTINEL_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, SENTINEL_GAP_MIN_COLS / 4);
    while (col <= last_col) {
        int row;
        if (!bone_walk_spot(map, col, AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (!glass_sentinels_add(field, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing)) {
            break;
        }
        placed++;
        col += enemy_ramp_gap(rng_range(&rng, SENTINEL_GAP_MIN_COLS, SENTINEL_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

Rect glass_sentinel_rect(const GlassSentinel *sentinel)
{
    return body_rect(&sentinel->body);
}

static float centre_x(const GlassSentinel *g)
{
    return g->body.pos.x + g->body.size.x / 2.0f;
}

static float feet_y(const GlassSentinel *g)
{
    return g->body.pos.y + g->body.size.y;
}

static bool floor_toward(const TileMap *map, const GlassSentinel *g, int dir)
{
    const float x = dir > 0 ? g->body.pos.x + g->body.size.x : g->body.pos.x - 2.0f;
    return tilemap_rect_is_blocked(map, (Rect){ x, feet_y(g) + 1.0f, 2.0f, 2.0f });
}

/* Runs it at `target` px/s. True when a wall stopped it. */
static bool move(GlassSentinel *g, const TileMap *map, float target)
{
    Body *body = &g->body;
    body->vel.x = approachf(body->vel.x, target, SENTINEL_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    return (contacts.left && g->facing < 0) || (contacts.right && g->facing > 0);
}

static void enter(GlassSentinel *g, SentinelState state, uint8_t event)
{
    g->state = state;
    g->timer = 0.0f;
    g->events |= event;
}

static bool sees(GlassSentinel *g, Rect him)
{
    const float across = (him.x + him.w / 2.0f) - centre_x(g);
    if (g->rest > 0.0f || fabsf(across) > SENTINEL_SIGHT_PX || fabsf((him.y + him.h) - feet_y(g)) > SENTINEL_SIGHT_UP_PX) {
        return false;
    }
    g->facing = across < 0.0f ? -1 : 1;
    g->body.vel.x = 0.0f;
    enter(g, SENTINEL_PLANTING, SENTINEL_EVENT_PLANT);
    return true;
}

static void march(GlassSentinel *g, const TileMap *map, Rect him)
{
    g->rest = maxf(g->rest - TICK_DT, 0.0f);
    if (sees(g, him)) {
        return;
    }
    const bool at_end = (centre_x(g) - g->home_x) * (float)g->facing > SENTINEL_PATROL_PX || !floor_toward(map, g, g->facing);
    if (at_end || move(g, map, (float)g->facing * SENTINEL_SPEED)) {
        g->body.vel.x = 0.0f;
        enter(g, SENTINEL_IDLE, 0);
        return;
    }
    g->walk_distance += fabsf(g->body.vel.x) * TICK_DT;
    if (g->walk_distance >= g->next_step) {
        g->next_step += SENTINEL_STEP_PX;
        g->events |= SENTINEL_EVENT_STEP;
    }
}

static void idle(GlassSentinel *g, const TileMap *map, Rect him)
{
    g->rest = maxf(g->rest - TICK_DT, 0.0f);
    (void)move(g, map, 0.0f);
    if (sees(g, him)) {
        return;
    }
    g->timer += TICK_DT;
    if (g->timer >= SENTINEL_IDLE_TIME) {
        g->facing = -g->facing;
        enter(g, SENTINEL_MARCHING, 0);
    }
}

static void stand_for(GlassSentinel *g, const TileMap *map, float seconds, SentinelState next, uint8_t event)
{
    (void)move(g, map, 0.0f);
    g->timer += TICK_DT;
    if (g->timer >= seconds) {
        enter(g, next, event);
    }
}

static void recover(GlassSentinel *g, const TileMap *map)
{
    stand_for(g, map, SENTINEL_RECOVER_TIME, SENTINEL_MARCHING, 0);
    if (g->state == SENTINEL_MARCHING) {
        g->rest = SENTINEL_REST_TIME;
    }
}

static void reel(GlassSentinel *g, const TileMap *map)
{
    if (g->body.vel.x != 0.0f && !floor_toward(map, g, g->body.vel.x > 0.0f ? 1 : -1)) {
        g->body.vel.x = 0.0f;                              /* thrown back to the edge of its floor, not over it */
    }
    stand_for(g, map, SENTINEL_HURT_TIME, SENTINEL_MARCHING, 0);
}

/* The crack ripple runs on from the stamp, whatever the sentinel does next, and is gone at its end. */
static void run_ripple(GlassSentinel *g)
{
    if (g->ripple <= 0.0f) {
        return;
    }
    g->ripple += SENTINEL_RIPPLE_SPEED * TICK_DT;
    if (g->ripple > SENTINEL_RIPPLE_PX) {
        g->ripple = 0.0f;
    }
}

static void update_one(GlassSentinel *g, const TileMap *map, FlingScreen screen, Rect him)
{
    g->events = 0;
    bool thawed = false;
    if (g->state != SENTINEL_FLUNG && freeze_tick(&g->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        g->events |= SENTINEL_EVENT_THAWED;
    }
    run_ripple(g);
    switch (g->state) {
    case SENTINEL_MARCHING:
        march(g, map, him);
        break;
    case SENTINEL_IDLE:
        idle(g, map, him);
        break;
    case SENTINEL_PLANTING:
        stand_for(g, map, SENTINEL_PLANT_TIME, SENTINEL_STAMPING, SENTINEL_EVENT_STAMP);
        if (g->state == SENTINEL_STAMPING) {
            g->ripple = 1.0f;
        }
        break;
    case SENTINEL_STAMPING:
        stand_for(g, map, SENTINEL_STAMP_TIME, SENTINEL_RECOVERING, 0);
        break;
    case SENTINEL_RECOVERING:
        recover(g, map);
        break;
    case SENTINEL_HURT:
        reel(g, map);
        break;
    case SENTINEL_FLUNG:
    default:
        g->active = fling_step(&g->body, &g->timer, screen);
        break;
    }
}

void glass_sentinels_update(GlassSentinelField *field, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], map, field->screen, him);
        }
    }
}

static bool can_be_hit(const GlassSentinel *g, Rect area)
{
    return g->active && g->state != SENTINEL_FLUNG && g->state != SENTINEL_HURT && rect_overlaps(glass_sentinel_rect(g), area);
}

int glass_sentinels_strike(GlassSentinelField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        GlassSentinel *g = &field->items[i];
        if (!can_be_hit(g, area)) {
            continue;
        }
        count++;
        g->hits_left--;
        g->frozen = 0.0f;
        g->ripple = 0.0f;
        g->facing = dir < 0 ? 1 : -1;                      /* a blow turns it to face the way it came from */
        if (g->hits_left > 0) {
            g->body.vel.x = (dir < 0 ? -1.0f : 1.0f) * SENTINEL_KNOCK_SPEED;
            enter(g, SENTINEL_HURT, SENTINEL_EVENT_HURT);
            continue;
        }
        g->facing = dir < 0 ? -1 : 1;
        g->body.vel = fling_launch(centre_x(g), g->facing, field->screen);
        enter(g, SENTINEL_FLUNG, SENTINEL_EVENT_STRUCK);
    }
    return count;
}

int glass_sentinels_freeze(GlassSentinelField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        GlassSentinel *g = &field->items[i];
        if (can_be_hit(g, area) && freeze_start(&g->frozen)) {
            g->events |= SENTINEL_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

static Rect ripple_rect(const GlassSentinel *g)
{
    const float from = centre_x(g) + (float)g->facing * SENTINEL_FOOT_PX;
    return (Rect){ g->facing > 0 ? from : from - g->ripple, feet_y(g) - RIPPLE_H, g->ripple, RIPPLE_H };
}

int glass_sentinels_touching(const GlassSentinelField *field, Rect body, int *push)
{
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        const GlassSentinel *g = &field->items[i];
        if (!g->active || g->state == SENTINEL_FLUNG || g->state == SENTINEL_HURT || g->frozen > 0.0f) {
            continue;
        }
        const bool cracks = g->ripple > 0.0f && rect_overlaps(ripple_rect(g), body);
        if (cracks || rect_overlaps(glass_sentinel_rect(g), body)) {
            if (push != NULL) {
                *push = cracks ? g->facing : (body.x + body.w / 2.0f < centre_x(g) ? -1 : 1);
            }
            return i;
        }
    }
    return -1;
}

int glass_sentinels_count(const GlassSentinelField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}

static int step_of(float amount, float each, int count)
{
    const int i = (int)(amount / each);
    return i < 0 ? 0 : (i >= count ? count - 1 : i);
}

int glass_sentinel_frame(const GlassSentinel *sentinel)
{
    switch (sentinel->state) {
    case SENTINEL_PLANTING:
        return SENTINEL_FRAME_PLANT + step_of(sentinel->timer, PLANT_SECONDS, SENTINEL_PLANT_FRAMES);
    case SENTINEL_STAMPING:
        return SENTINEL_FRAME_STAMP + step_of(sentinel->timer, STAMP_SECONDS, SENTINEL_STAMP_FRAMES);
    case SENTINEL_RECOVERING:
        return SENTINEL_FRAME_RECOVER;
    case SENTINEL_IDLE:
        return SENTINEL_FRAME_IDLE + (int)(sentinel->timer / IDLE_SECONDS) % SENTINEL_IDLE_FRAMES;
    case SENTINEL_HURT:
    case SENTINEL_FLUNG:
        return SENTINEL_FRAME_HIT + step_of(sentinel->timer, HIT_SECONDS, SENTINEL_HIT_FRAMES);
    default:
        return SENTINEL_FRAME_MARCH + (int)(sentinel->walk_distance / STRIDE_PX) % SENTINEL_MARCH_FRAMES;
    }
}

int glass_sentinel_glow(const GlassSentinel *sentinel)
{
    static const int k_plant[SENTINEL_PLANT_FRAMES] = { 1, 2, 2, 3 };
    static const int k_stamp[SENTINEL_STAMP_FRAMES] = { 3, 3, 3, 2, 1 };
    const int frame = glass_sentinel_frame(sentinel);
    if (sentinel->state == SENTINEL_PLANTING) {
        return k_plant[frame - SENTINEL_FRAME_PLANT];
    }
    if (sentinel->state == SENTINEL_STAMPING) {
        return k_stamp[frame - SENTINEL_FRAME_STAMP];
    }
    return sentinel->state == SENTINEL_RECOVERING ? 0 : 1;
}
