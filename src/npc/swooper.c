/*
 * swooper.[ch] - The Gravebat Swoopers of Abandoned Mine (see swooper.h).
 */
#include "npc/swooper.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define SWOOPER_STREAM 0x5B00BE45u
#define PI_F 3.14159265f

void swoopers_clear(SwooperField *swoopers)
{
    memset(swoopers, 0, sizeof *swoopers);
}

bool swoopers_add(SwooperField *swoopers, float x, float roof_y, Facing facing)
{
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        Swooper *swooper = &swoopers->items[i];
        if (swooper->active) {
            continue;
        }
        memset(swooper, 0, sizeof *swooper);
        swooper->active = true;
        swooper->state = SWOOPER_HANGING;
        swooper->facing = (int)facing;
        swooper->body.size = (Vec2){ SWOOPER_WIDTH, SWOOPER_HEIGHT };
        swooper->hang_x = x;
        swooper->hang_y = roof_y;
        swooper->body.pos = (Vec2){ x - SWOOPER_WIDTH / 2.0f, roof_y };
        swooper->rest = 0.0f;
        return true;
    }
    return false;
}

Rect swooper_rect(const Swooper *swooper)
{
    return body_rect(&swooper->body);
}

bool swooper_is_dangerous(const Swooper *swooper)
{
    return swooper->active && swooper->state != SWOOPER_FLUNG;
}

/* ---- Placement ---------------------------------------------------------- */

static bool roof_is_good(const TileMap *map, int col)
{
    for (int dc = -1; dc <= 1; dc++) {
        if (!tilemap_is_solid(map, col + dc, CAVE_ROOF_ROWS - 1) || tilemap_get(map, col + dc, CAVE_ROOF_ROWS) != TILE_EMPTY) {
            return false;
        }
    }
    return true;
}

int swoopers_place(SwooperField *swoopers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SWOOPER_STREAM ^ (uint32_t)first_col));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, SWOOPER_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        if (!roof_is_good(map, col)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (swoopers_add(swoopers, ((float)col + 0.5f) * (float)TILE_SIZE, (float)(CAVE_ROOF_ROWS * TILE_SIZE), facing)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, SWOOPER_GAP_MIN_COLS, SWOOPER_GAP_MAX_COLS) * gap_percent / 100, col, level_first, level_last);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

/* The y of the first solid tile at or below pixel row `from_y` in the column of world x, or the screen's bottom. */
static float floor_y_under(const TileMap *map, float x, float from_y)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    for (int row = (int)floorf(from_y / (float)TILE_SIZE); row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row)) {
            return (float)(row * TILE_SIZE);
        }
    }
    return (float)SCREEN_H;
}

/* Does the roof hold on the dive's far end? */
static bool roof_at(const TileMap *map, float x)
{
    return tilemap_is_solid(map, (int)floorf(x / (float)TILE_SIZE), CAVE_ROOF_ROWS - 1);
}

static void wake(Swooper *swooper, const TileMap *map, Vec2 target)
{
    const float dir = target.x >= swooper->hang_x ? 1.0f : -1.0f;
    swooper->state = SWOOPER_ALERT;
    swooper->timer = 0.0f;
    swooper->facing = (int)dir;
    swooper->start_x = swooper->hang_x;
    const float far_x = swooper->hang_x + dir * SWOOPER_DIVE_SPAN_PX;
    swooper->end_x = roof_at(map, far_x) ? far_x : swooper->hang_x - dir * SWOOPER_DIVE_SPAN_PX;     /* it climbs back to a roof that is there */
    swooper->depth = clampf(target.y - swooper->hang_y, SWOOPER_DIVE_MIN_DEPTH_PX, SWOOPER_DIVE_MAX_DEPTH_PX);
    swooper->events |= SWOOPER_EVENT_ALERT;
}

static void fly(Swooper *swooper, const TileMap *map)
{
    const float u = clampf(swooper->timer / SWOOPER_DIVE_TIME, 0.0f, 1.0f);
    const float x = swooper->start_x + (swooper->end_x - swooper->start_x) * u;
    float y = swooper->hang_y + swooper->depth * sinf(PI_F * u);
    y = minf(y, floor_y_under(map, x, swooper->hang_y) - SWOOPER_HEIGHT - 2.0f);                 /* never through the floor */
    swooper->body.pos = (Vec2){ x - SWOOPER_WIDTH / 2.0f, y };
    swooper->flap_phase += TICK_DT * 14.0f;
    if (fmodf(swooper->flap_phase, 2.0f * PI_F) < 14.0f * TICK_DT) {
        swooper->events |= SWOOPER_EVENT_FLAP;
    }
}

static void update_one(Swooper *swooper, const TileMap *map, FlingScreen screen, Vec2 target, bool target_ok)
{
    swooper->events = 0;
    bool thawed = false;
    if (freeze_tick(&swooper->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        swooper->events |= SWOOPER_EVENT_THAWED;
    }
    switch (swooper->state) {
    case SWOOPER_HANGING:
        swooper->rest = maxf(swooper->rest - TICK_DT, 0.0f);
        if (target_ok && swooper->rest <= 0.0f && fabsf(target.x - swooper->hang_x) < SWOOPER_TRIGGER_PX && target.y > swooper->hang_y) {
            wake(swooper, map, target);
        }
        break;
    case SWOOPER_ALERT:
        swooper->timer += TICK_DT;
        if (swooper->timer >= SWOOPER_ALERT_TIME) {
            swooper->state = SWOOPER_DIVING;
            swooper->timer = 0.0f;
            swooper->events |= SWOOPER_EVENT_DIVE;
        }
        break;
    case SWOOPER_DIVING:
        swooper->timer += TICK_DT;
        fly(swooper, map);
        if (swooper->timer >= SWOOPER_DIVE_TIME) {
            swooper->state = SWOOPER_HANGING;
            swooper->hang_x = swooper->end_x;
            swooper->body.pos = (Vec2){ swooper->hang_x - SWOOPER_WIDTH / 2.0f, swooper->hang_y };
            swooper->rest = SWOOPER_REST_TIME;
            swooper->events |= SWOOPER_EVENT_PERCH;
        }
        break;
    case SWOOPER_FLUNG:
    default:
        swooper->active = fling_step(&swooper->body, &swooper->timer, screen);
        break;
    }
}

void swoopers_update(SwooperField *swoopers, const TileMap *map, Vec2 target, bool target_ok)
{
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        if (swoopers->items[i].active) {
            update_one(&swoopers->items[i], map, swoopers->screen, target, target_ok);
        }
    }
}

int swoopers_strike(SwooperField *swoopers, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        Swooper *swooper = &swoopers->items[i];
        if (!swooper_is_dangerous(swooper) || !rect_overlaps(swooper_rect(swooper), area)) {
            continue;
        }
        swooper->state = SWOOPER_FLUNG;
        swooper->timer = 0.0f;
        swooper->frozen = 0.0f;
        swooper->facing = dir < 0 ? -1 : 1;
        swooper->body.vel = fling_launch(swooper->body.pos.x + swooper->body.size.x / 2.0f, swooper->facing, swoopers->screen);
        swooper->events |= SWOOPER_EVENT_STRUCK;
        count++;
    }
    return count;
}

int swoopers_freeze(SwooperField *swoopers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        Swooper *swooper = &swoopers->items[i];
        if (swooper_is_dangerous(swooper) && rect_overlaps(swooper_rect(swooper), area) && freeze_start(&swooper->frozen)) {
            swooper->events |= SWOOPER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int swoopers_touching(const SwooperField *swoopers, Rect body)
{
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        const Swooper *swooper = &swoopers->items[i];
        if (swooper->active && swooper->state == SWOOPER_DIVING && swooper->frozen <= 0.0f && rect_overlaps(swooper_rect(swooper), body)) {
            return i;
        }
    }
    return -1;
}

int swoopers_count(const SwooperField *swoopers)
{
    int count = 0;
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        count += swoopers->items[i].active ? 1 : 0;
    }
    return count;
}

SwooperPose swooper_pose(const Swooper *swooper)
{
    SwooperPose pose = { 0.0f, 0.0f, 0.0f, swooper->state == SWOOPER_HANGING, freeze_amount(swooper->frozen) };
    switch (swooper->state) {
    case SWOOPER_ALERT:
        pose.eyes = fmodf(swooper->timer * 12.0f, 2.0f) < 1.0f ? 1.0f : 0.25f;       /* the flash: on and off six times in half a second */
        pose.wings = clampf(swooper->timer / SWOOPER_ALERT_TIME, 0.0f, 1.0f) * 0.5f; /* the wings begin to open */
        break;
    case SWOOPER_DIVING: {
        const float u = clampf(swooper->timer / SWOOPER_DIVE_TIME, 0.0f, 1.0f);
        pose.eyes = 1.0f;
        pose.wings = 0.5f + 0.5f * sinf(swooper->flap_phase);
        pose.tilt = cosf(PI_F * u);                                                  /* nose down going in, up coming out */
        break;
    }
    case SWOOPER_FLUNG:
        pose.eyes = 1.0f;
        pose.wings = 1.0f;
        break;
    case SWOOPER_HANGING:
    default:
        pose.eyes = 0.0f;
        break;
    }
    return pose;
}
