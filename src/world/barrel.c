/*
 * barrel.c - The wreck's rolling casks, cannonballs and crates (see barrel.h).
 */
#include "world/barrel.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "npc/freeze.h"
#include "core/mathutil.h"

#define SPAWN_SCAN_COLS 6       /* where there is no floor at the edge, it looks this many columns in for one */
#define STREAM          0xBA22E1A5u

void barrels_init(BarrelField *field, uint32_t seed)
{
    memset(field, 0, sizeof *field);
    rng_seed(&field->rng, rng_hash(seed ^ STREAM));
    field->wait = BARREL_GAP_MAX;
}

bool barrels_add_zone(BarrelField *field, int first_col, int last_col)
{
    if (field->zone_count >= MAX_BARREL_ZONES || last_col < first_col) {
        return false;
    }
    field->zones[field->zone_count++] = (BarrelZone){ first_col, last_col };
    return true;
}

int barrels_zone_at(const BarrelField *field, int col)
{
    for (int i = 0; i < field->zone_count; i++) {
        if (col >= field->zones[i].first_col && col <= field->zones[i].last_col) {
            return i;
        }
    }
    return -1;
}

Rect barrel_rect(const Barrel *barrel)
{
    return body_rect(&barrel->body);
}

static float size_of(BarrelKind kind)
{
    return kind == BARREL_BALL ? BARREL_BALL_SIZE_PX : BARREL_SIZE_PX;
}

/* The y of the first firm surface at world x, from the top of the level, or a huge number when there is none. */
static float surface_at(const TileMap *map, float x)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_is_support(map, col, row)) {
            return (float)(row * TILE_SIZE);
        }
    }
    return 1.0e9f;
}

static void begin_warning(BarrelField *field)
{
    for (int i = 0; i < MAX_BARRELS; i++) {
        Barrel *barrel = &field->items[i];
        if (barrel->active) {
            continue;
        }
        memset(barrel, 0, sizeof *barrel);
        barrel->active = true;
        barrel->state = BARREL_WARNING;
        barrel->kind = (BarrelKind)rng_range(&field->rng, 0, BARREL_KINDS - 1);
        barrel->events = BARREL_EVENT_WARN;
        field->wait = rng_float(&field->rng, BARREL_GAP_MIN, BARREL_GAP_MAX);
        return;
    }
}

/* It comes on at the right edge of the screen, standing on the first floor found there (or a little way in): false when there is none (it never comes). */
static bool enter(Barrel *barrel, const TileMap *map, float screen_right)
{
    const float size = size_of(barrel->kind);
    for (int dc = 0; dc < SPAWN_SCAN_COLS; dc++) {
        const float x = screen_right + BARREL_SPAWN_MARGIN_PX - (float)(dc * TILE_SIZE);
        const float top = surface_at(map, x);
        if (top < 1.0e8f) {
            barrel->body.size = (Vec2){ size, size };
            barrel->body.pos = (Vec2){ x - size / 2.0f, top - size };
            barrel->body.vel = (Vec2){ -BARREL_SPEED, 0.0f };
            return true;
        }
    }
    return false;
}

static void pop(Barrel *barrel, uint8_t event)
{
    barrel->state = BARREL_POPPING;
    barrel->timer = 0.0f;
    barrel->body.vel = (Vec2){ 0.0f, 0.0f };
    barrel->events |= event;
}

static void roll(Barrel *barrel, const TileMap *map)
{
    Body *body = &barrel->body;
    body->vel.x = approachf(body->vel.x, -BARREL_SPEED, BARREL_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left) {
        Body hop = *body;
        hop.pos.y -= (float)(BARREL_JUMP_ROWS * TILE_SIZE) + 1.0f;
        hop.pos.x -= 2.0f;
        if (!tilemap_rect_is_blocked(map, body_rect(&hop))) {           /* a step of one row: it hops it */
            *body = hop;
            body->vel.x = -BARREL_SPEED;
            barrel->events |= BARREL_EVENT_BOUNCE;
        } else {
            pop(barrel, BARREL_EVENT_BURST);                            /* a wall: it bursts */
            return;
        }
    }
    barrel->spin += body->vel.x * TICK_DT * 2.0f / body->size.x;        /* radians: it rolls without slipping */
}

static void update_barrel(Barrel *barrel, const TileMap *map, float screen_left, float screen_right)
{
    barrel->events = 0;
    if (freeze_tick(&barrel->frozen, NULL)) {
        return;
    }
    barrel->timer += TICK_DT;
    switch (barrel->state) {
    case BARREL_WARNING:
        if (barrel->timer >= BARREL_WARN_TIME) {
            if (enter(barrel, map, screen_right)) {
                barrel->state = BARREL_ROLLING;
                barrel->timer = 0.0f;
                barrel->events |= BARREL_EVENT_ENTER;
            } else {
                barrel->active = false;                 /* no floor at the edge: it never comes */
            }
        }
        break;
    case BARREL_ROLLING:
        roll(barrel, map);
        if (barrel->body.pos.x + barrel->body.size.x < screen_left - BARREL_SPAWN_MARGIN_PX || barrel->body.pos.y > tilemap_pixel_height(map)) {
            barrel->active = false;                     /* off the left of the screen, or into the water */
        }
        break;
    case BARREL_POPPING:
        barrel->active = barrel->timer < BARREL_POP_TIME;
        break;
    }
}

void barrels_update(BarrelField *field, const TileMap *map, float screen_left, float screen_right, float target_x)
{
    for (int i = 0; i < MAX_BARRELS; i++) {
        if (field->items[i].active) {
            update_barrel(&field->items[i], map, screen_left, screen_right);
        }
    }
    if (barrels_zone_at(field, (int)floorf(target_x / (float)TILE_SIZE)) < 0) {
        return;
    }
    field->wait -= TICK_DT;
    if (field->wait <= 0.0f) {
        begin_warning(field);
        if (field->wait <= 0.0f) {
            field->wait = BARREL_GAP_MIN;               /* the pool was full: try again soon */
        }
    }
}

int barrels_touching(const BarrelField *field, Rect body)
{
    for (int i = 0; i < MAX_BARRELS; i++) {
        const Barrel *barrel = &field->items[i];
        if (barrel->active && barrel->state == BARREL_ROLLING && barrel->frozen <= 0.0f && rect_overlaps(barrel_rect(barrel), body)) {
            return i;
        }
    }
    return -1;
}

int barrels_strike(BarrelField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_BARRELS; i++) {
        Barrel *barrel = &field->items[i];
        if (barrel->active && barrel->state == BARREL_ROLLING && rect_overlaps(barrel_rect(barrel), area)) {
            pop(barrel, BARREL_EVENT_POP);
            count++;
        }
    }
    return count;
}

float barrels_warning(const BarrelField *field)
{
    float best = 0.0f;
    for (int i = 0; i < MAX_BARRELS; i++) {
        const Barrel *barrel = &field->items[i];
        if (barrel->active && barrel->state == BARREL_WARNING) {
            best = maxf(best, clampf(barrel->timer / BARREL_WARN_TIME, 0.0f, 1.0f));
        }
    }
    return best;
}

int barrels_rolling(const BarrelField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_BARRELS; i++) {
        count += field->items[i].active && field->items[i].state == BARREL_ROLLING ? 1 : 0;
    }
    return count;
}
