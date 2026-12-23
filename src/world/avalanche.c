/*
 * avalanche.[ch] - Blizzard Pass's giant snowballs (see avalanche.h).
 */
#include "world/avalanche.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "npc/freeze.h"
#include "core/mathutil.h"

#define RISE_SPEED     140.0f   /* px/s: how fast a ball climbs a step it rolls over */
#define SPAWN_SCAN_COLS 6       /* where there is no floor at the edge, it looks this many columns in for one */

void avalanche_init(AvalancheField *field, uint32_t seed)
{
    memset(field, 0, sizeof *field);
    rng_seed(&field->rng, rng_hash(seed ^ 0x5A10BA11u));
    field->wait = SNOWBALL_GAP_MAX;
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        field->items[i].last_sled = -1;
    }
}

bool avalanche_add_zone(AvalancheField *field, int first_col, int last_col, bool ridge)
{
    if (field->zone_count >= MAX_AVALANCHE_ZONES) {
        return false;
    }
    field->zones[field->zone_count++] = (AvalancheZone){ first_col, last_col, ridge };
    return true;
}

bool avalanche_add_sled(AvalancheField *field, int col, int cols)
{
    if (field->sled_count >= MAX_SLEDS) {
        return false;
    }
    field->sleds[field->sled_count++] = (Sled){ col, cols };
    return true;
}

int avalanche_zone_at(const AvalancheField *field, int col)
{
    for (int i = 0; i < field->zone_count; i++) {
        if (col >= field->zones[i].first_col && col <= field->zones[i].last_col) {
            return i;
        }
    }
    return -1;
}

Rect snowball_rect(const Snowball *ball)
{
    return (Rect){ ball->pos.x - SNOWBALL_RADIUS_PX, ball->pos.y - SNOWBALL_RADIUS_PX, SNOWBALL_RADIUS_PX * 2.0f, SNOWBALL_RADIUS_PX * 2.0f };
}

/* ---- The ground under a ball ---------------------------------------------- */

/* The y of the first surface at or under world y `from` in the column of world x, or a huge number when there is none. */
static float surface_below(const TileMap *map, float x, float from)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    for (int row = (int)floorf(from / (float)TILE_SIZE); row < map->rows; row++) {
        if (tilemap_is_support(map, col, row)) {
            return (float)(row * TILE_SIZE);
        }
    }
    return 1.0e9f;
}

/* The highest surface under the ball's three feet (its middle and either side of it). */
static float support_of(const TileMap *map, const Snowball *ball)
{
    const float from = ball->pos.y - SNOWBALL_RADIUS_PX * 0.5f;
    const float reach = SNOWBALL_RADIUS_PX * 0.7f;
    return minf(surface_below(map, ball->pos.x, from), minf(surface_below(map, ball->pos.x - reach, from), surface_below(map, ball->pos.x + reach, from)));
}

/* Is there a wall in its way: something solid at the height of the ball's upper half, ahead of it? */
static bool wall_ahead(const TileMap *map, const Snowball *ball)
{
    const Rect probe = { ball->pos.x - SNOWBALL_RADIUS_PX - 1.0f, ball->pos.y - SNOWBALL_RADIUS_PX + 2.0f, 2.0f, SNOWBALL_RADIUS_PX * 2.0f - SNOWBALL_CLIMB_PX - 4.0f };
    return tilemap_rect_is_blocked(map, probe);
}

/* The sled whose columns hold the world x, or -1. */
static int sled_under(const AvalancheField *field, float x)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    for (int i = 0; i < field->sled_count; i++) {
        if (col >= field->sleds[i].col && col < field->sleds[i].col + field->sleds[i].cols) {
            return i;
        }
    }
    return -1;
}

/* ---- Behaviour ------------------------------------------------------------ */

static void begin_warning(AvalancheField *field, bool ridge)
{
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        Snowball *ball = &field->items[i];
        if (ball->active) {
            continue;
        }
        memset(ball, 0, sizeof *ball);
        ball->active = true;
        ball->state = SNOWBALL_WARNING;
        ball->bones = rng_range(&field->rng, 0, SNOWBALL_BONES_ONE_IN - 1) == 0;
        ball->variant = rng_range(&field->rng, 0, 3);
        ball->last_sled = -1;
        ball->events = SNOWBALL_EVENT_WARN;
        field->wait = ridge ? rng_float(&field->rng, SNOWBALL_RIDGE_GAP_MIN, SNOWBALL_RIDGE_GAP_MAX)
                            : rng_float(&field->rng, SNOWBALL_GAP_MIN, SNOWBALL_GAP_MAX);
        return;
    }
}

/* It comes on at the right edge of the screen, standing on the first floor found there (or a little way in): false when there is none (it never comes). */
static bool enter(Snowball *ball, const TileMap *map, float screen_right)
{
    for (int dc = 0; dc < SPAWN_SCAN_COLS; dc++) {
        const float x = screen_right + SNOWBALL_SPAWN_MARGIN_PX - (float)(dc * TILE_SIZE);
        const float top = surface_below(map, x, 0.0f);
        if (top < 1.0e8f) {
            ball->pos = (Vec2){ x, top - SNOWBALL_RADIUS_PX };
            ball->vel = (Vec2){ -AVALANCHE_SPEED, 0.0f };
            return true;
        }
    }
    return false;
}

static void roll(AvalancheField *field, Snowball *ball, const TileMap *map)
{
    ball->pos.x += ball->vel.x * TICK_DT;
    ball->roll += ball->vel.x * TICK_DT / SNOWBALL_RADIUS_PX;
    if (wall_ahead(map, ball)) {
        ball->state = SNOWBALL_BURSTING;
        ball->timer = 0.0f;
        ball->vel = (Vec2){ 0.0f, 0.0f };
        ball->events |= SNOWBALL_EVENT_BURST;
        return;
    }
    const float target = support_of(map, ball) - SNOWBALL_RADIUS_PX;
    const bool in_flight = ball->vel.y != 0.0f || ball->pos.y < target - 0.5f;
    if (in_flight) {
        ball->vel.y += GRAVITY * TICK_DT;
        ball->pos.y += ball->vel.y * TICK_DT;
        if (ball->pos.y >= target && ball->vel.y >= 0.0f) {
            if (ball->vel.y > SNOWBALL_RADIUS_PX * 4.0f) {
                ball->events |= SNOWBALL_EVENT_LAND;
            }
            ball->pos.y = target;
            ball->vel.y = 0.0f;
        }
    } else {
        ball->pos.y = approachf(ball->pos.y, target, RISE_SPEED * TICK_DT);
        const int sled = sled_under(field, ball->pos.x);
        if (sled >= 0 && sled != ball->last_sled) {
            ball->last_sled = sled;
            ball->vel.y = -SLED_KICK;
            ball->events |= SNOWBALL_EVENT_SLED;
        }
    }
}

static void update_ball(AvalancheField *field, Snowball *ball, const TileMap *map, float screen_left, float screen_right)
{
    ball->events = 0;
    if (freeze_tick(&ball->frozen, NULL)) {
        return;
    }
    ball->timer += TICK_DT;
    switch (ball->state) {
    case SNOWBALL_WARNING:
        if (ball->timer >= SNOWBALL_WARN_TIME) {
            if (enter(ball, map, screen_right)) {
                ball->state = SNOWBALL_ROLLING;
                ball->timer = 0.0f;
                ball->events |= SNOWBALL_EVENT_ENTER;
            } else {
                ball->active = false;               /* no floor at the edge: it never comes */
            }
        }
        break;
    case SNOWBALL_ROLLING:
        roll(field, ball, map);
        if (ball->pos.x < screen_left - SNOWBALL_RADIUS_PX * 2.0f || ball->pos.y > tilemap_pixel_height(map) + SNOWBALL_RADIUS_PX) {
            ball->active = false;
        }
        break;
    case SNOWBALL_BURSTING:
        ball->active = ball->timer < AVALANCHE_BURST_TIME;
        break;
    }
}

void avalanche_update(AvalancheField *field, const TileMap *map, float screen_left, float screen_right, float target_x)
{
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        if (field->items[i].active) {
            update_ball(field, &field->items[i], map, screen_left, screen_right);
        }
    }
    const int zone = avalanche_zone_at(field, (int)floorf(target_x / (float)TILE_SIZE));
    if (zone < 0) {
        return;
    }
    field->wait -= TICK_DT;
    if (field->wait <= 0.0f) {
        begin_warning(field, field->zones[zone].ridge);
        if (field->wait <= 0.0f) {
            field->wait = SNOWBALL_GAP_MIN;         /* the pool was full: try again soon */
        }
    }
}

int avalanche_touching(const AvalancheField *field, Rect body)
{
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        const Snowball *ball = &field->items[i];
        if (ball->active && ball->state == SNOWBALL_ROLLING && ball->frozen <= 0.0f && rect_overlaps(snowball_rect(ball), body)) {
            return i;
        }
    }
    return -1;
}

float avalanche_warning(const AvalancheField *field)
{
    float best = 0.0f;
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        const Snowball *ball = &field->items[i];
        if (ball->active && ball->state == SNOWBALL_WARNING) {
            best = maxf(best, clampf(ball->timer / SNOWBALL_WARN_TIME, 0.0f, 1.0f));
        }
    }
    return best;
}

int avalanche_rolling(const AvalancheField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        count += field->items[i].active && field->items[i].state == SNOWBALL_ROLLING ? 1 : 0;
    }
    return count;
}
