/*
 * jumper.c - The Jack-in-the-Box Jumpers of the Elf Workshop (see jumper.h).
 */
#include "npc/jumper.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define JUMPER_STREAM   0x1AC4B0C5u
#define JUMPER_SPRING_WIDTH    6.0f

void jumpers_clear(JumperField *jumpers)
{
    memset(jumpers, 0, sizeof *jumpers);
}

bool jumpers_add(JumperField *jumpers, Vec2 feet, uint32_t seed)
{
    for (int i = 0; i < MAX_JUMPERS; i++) {
        if (!jumpers->items[i].active) {
            jumpers->items[i] = (Jumper){ .active = true, .state = JUMPER_RESTING, .feet = feet, .colour = (int)(rng_hash(seed ^ JUMPER_STREAM) % (uint32_t)JUMPER_COLOURS) };
            return true;
        }
    }
    return false;
}

/* ---- Placement ---------------------------------------------------------- */

static int floor_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType tile = tilemap_get(map, col, row);
        if (tile == TILE_GROUND || tile == TILE_BELT) {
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
    for (int dc = -1; dc <= 1; dc++) {
        if (floor_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= JUMPER_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int jumpers_place(JumperField *jumpers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    jumpers_clear(jumpers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ JUMPER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, JUMPER_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_JUMPERS) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        if (jumpers_add(jumpers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, JUMPER_GAP_MIN_COLS, JUMPER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float state_time(JumperState state)
{
    switch (state) {
    case JUMPER_RESTING:
        return JUMPER_REST_TIME;
    case JUMPER_RATTLING:
        return JUMPER_RATTLE_TIME;
    case JUMPER_RISING:
        return JUMPER_RISE_TIME;
    case JUMPER_HOLDING:
        return JUMPER_HOLD_TIME;
    case JUMPER_FALLING:
    case JUMPER_KNOCKED:                        /* (flying: it is not timed) */
    default:
        return JUMPER_FALL_TIME;
    }
}

/* The next state of the cycle, and the event that comes with entering it. */
static void advance(Jumper *jumper)
{
    jumper->timer = 0.0f;
    switch (jumper->state) {
    case JUMPER_RESTING:
        jumper->state = JUMPER_RATTLING;
        jumper->events |= JUMPER_EVENT_RATTLE;
        break;
    case JUMPER_RATTLING:
        jumper->state = JUMPER_RISING;
        jumper->events |= JUMPER_EVENT_BURST;
        break;
    case JUMPER_RISING:
        jumper->state = JUMPER_HOLDING;
        break;
    case JUMPER_HOLDING:
        jumper->state = JUMPER_FALLING;
        break;
    case JUMPER_FALLING:
    case JUMPER_KNOCKED:                        /* (flying: it never gets here) */
    default:
        jumper->state = JUMPER_RESTING;
        jumper->events |= JUMPER_EVENT_CLOSE;
        break;
    }
}

void jumpers_update(JumperField *jumpers, float near_x)
{
    for (int i = 0; i < MAX_JUMPERS; i++) {
        Jumper *jumper = &jumpers->items[i];
        if (!jumper->active) {
            continue;
        }
        jumper->events = 0;
        bool thawed = false;
        if (freeze_tick(&jumper->frozen, &thawed)) {
            continue;
        }
        if (thawed) {
            jumper->events |= JUMPER_EVENT_THAWED;
        }
        const bool near = fabsf(jumper->feet.x - near_x) <= JUMPER_NEAR_PX;
        if (jumper->state == JUMPER_RESTING && !near) {
            jumper->timer = 0.0f;               /* it sleeps while he is away: the ambush starts when he comes */
            continue;
        }
        if (jumper->state == JUMPER_KNOCKED) {
            jumper->active = fling_step(&jumper->fly, &jumper->timer, jumpers->screen);
            jumper->feet = (Vec2){ jumper->fly.pos.x + JUMPER_BOX_WIDTH / 2.0f, jumper->fly.pos.y + JUMPER_BOX_HEIGHT };
            continue;
        }
        jumper->timer += TICK_DT;
        if (jumper->timer >= state_time(jumper->state)) {
            advance(jumper);
        }
    }
}

static float extension_of(const Jumper *jumper)
{
    const float u = clampf(jumper->timer / state_time(jumper->state), 0.0f, 1.0f);
    switch (jumper->state) {
    case JUMPER_RISING:
        return JUMPER_REACH_PX * (1.0f - (1.0f - u) * (1.0f - u));          /* bursts out fast and eases to a stop */
    case JUMPER_HOLDING:
    case JUMPER_KNOCKED:
        return JUMPER_REACH_PX;
    case JUMPER_FALLING:
        return JUMPER_REACH_PX * (1.0f - u * u);
    case JUMPER_RESTING:
    case JUMPER_RATTLING:
    default:
        return 0.0f;
    }
}

Rect jumper_crate_rect(const Jumper *jumper)
{
    return (Rect){ jumper->feet.x - JUMPER_BOX_WIDTH / 2.0f, jumper->feet.y - JUMPER_BOX_HEIGHT, JUMPER_BOX_WIDTH, JUMPER_BOX_HEIGHT };
}

Rect jumper_spring_rect(const Jumper *jumper)
{
    const float extension = extension_of(jumper);
    const float top = jumper->feet.y - JUMPER_BOX_HEIGHT;
    return extension <= 0.0f ? (Rect){ jumper->feet.x, top, 0.0f, 0.0f }
                             : (Rect){ jumper->feet.x - JUMPER_SPRING_WIDTH / 2.0f, top - extension, JUMPER_SPRING_WIDTH, extension };
}

Rect jumper_head_rect(const Jumper *jumper)
{
    const float extension = extension_of(jumper);
    const float top = jumper->feet.y - JUMPER_BOX_HEIGHT;
    return extension <= 0.0f ? (Rect){ jumper->feet.x, top, 0.0f, 0.0f }
                             : (Rect){ jumper->feet.x - JUMPER_HEAD_SIZE / 2.0f, top - extension - JUMPER_HEAD_SIZE, JUMPER_HEAD_SIZE, JUMPER_HEAD_SIZE };
}

static bool open_state(const Jumper *jumper)
{
    return jumper->state == JUMPER_RISING || jumper->state == JUMPER_HOLDING || jumper->state == JUMPER_FALLING;
}

/* Struck on the head: the whole toy is thrown at once, away from the blow, the penguin's arc (fling.h). */
static void knock(Jumper *jumper, float blow_x, FlingScreen screen)
{
    jumper->dir = jumper->feet.x < blow_x ? -1 : 1;           /* away from the blow */
    jumper->state = JUMPER_KNOCKED;
    jumper->fly = (Body){ .pos = { jumper->feet.x - JUMPER_BOX_WIDTH / 2.0f, jumper->feet.y - JUMPER_BOX_HEIGHT },
                          .size = { JUMPER_BOX_WIDTH, JUMPER_BOX_HEIGHT },
                          .vel = fling_launch(jumper->feet.x, jumper->dir, screen) };
    jumper->timer = 0.0f;
    jumper->frozen = 0.0f;
    jumper->events |= JUMPER_EVENT_STRUCK;
}

int jumpers_strike(JumperField *jumpers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_JUMPERS; i++) {
        Jumper *jumper = &jumpers->items[i];
        if (jumper->active && open_state(jumper) && rect_overlaps(jumper_head_rect(jumper), area)) {
            knock(jumper, area.x + area.w / 2.0f, jumpers->screen);
            count++;
        }
    }
    return count;
}

int jumpers_freeze(JumperField *jumpers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_JUMPERS; i++) {
        Jumper *jumper = &jumpers->items[i];
        if (jumper->active && jumper->state != JUMPER_KNOCKED &&
            (rect_overlaps(jumper_crate_rect(jumper), area) || rect_overlaps(jumper_spring_rect(jumper), area) || rect_overlaps(jumper_head_rect(jumper), area)) &&
            freeze_start(&jumper->frozen)) {
            jumper->events |= JUMPER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int jumpers_touching(const JumperField *jumpers, Rect body)
{
    for (int i = 0; i < MAX_JUMPERS; i++) {
        const Jumper *jumper = &jumpers->items[i];
        if (jumper->active && open_state(jumper) && jumper->frozen <= 0.0f && rect_overlaps(jumper_spring_rect(jumper), body)) {
            return i;
        }
    }
    return -1;
}

int jumpers_count(const JumperField *jumpers)
{
    int count = 0;
    for (int i = 0; i < MAX_JUMPERS; i++) {
        count += jumpers->items[i].active ? 1 : 0;
    }
    return count;
}

JumperPose jumper_pose(const Jumper *jumper)
{
    JumperPose pose = { extension_of(jumper), 0.0f, 0.0f, 0.0f, freeze_amount(jumper->frozen) };
    if (jumper->state == JUMPER_RATTLING && jumper->frozen <= 0.0f) {
        pose.rattle = sinf(jumper->timer * 90.0f) * clampf(jumper->timer / JUMPER_RATTLE_TIME * 2.0f, 0.3f, 1.0f);
    }
    pose.lid = jumper->state == JUMPER_RESTING || jumper->state == JUMPER_RATTLING ? 0.0f : 1.0f;
    if (jumper->state == JUMPER_KNOCKED) {
        pose.knocked = clampf(jumper->timer / 0.15f, 0.0f, 1.0f);      /* the head slumps in the first few frames of the flight */
    }
    return pose;
}
