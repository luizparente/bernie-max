/*
 * burrower.[ch] - The worms that lie in the floor of the cave and burst out at him.
 */
#include "npc/burrower.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"
#include "items/candycane.h"

void burrowers_clear(BurrowerField *burrowers)
{
    memset(burrowers, 0, sizeof *burrowers);
}

bool burrowers_add(BurrowerField *burrowers, Vec2 spot, uint32_t seed)
{
    for (int i = 0; i < MAX_BURROWERS; i++) {
        Burrower *burrower = &burrowers->items[i];
        if (burrower->active) {
            continue;
        }
        memset(burrower, 0, sizeof *burrower);
        burrower->active = true;
        burrower->spot = spot;
        burrower->colour = worm_colour_roll(seed ^ (uint32_t)(spot.x * 31.0f));
        burrower->armed = true;
        burrower->facing = 1;
        rng_seed(&burrower->rng, rng_hash(seed ^ (uint32_t)(spot.x * 23.0f) ^ 0xB0220E4u));
        return true;
    }
    return false;
}

/* Is `x` within the reach of a walker's patrol? */
static bool near_a_walker(const PenguinField *walkers, float x)
{
    for (int i = 0; walkers != NULL && i < MAX_PENGUINS; i++) {
        if (walkers->items[i].active && fabsf(walkers->items[i].home_x - x) < BURROWER_WALKER_CLEAR_PX) {
            return true;
        }
    }
    return false;
}

int burrowers_place(BurrowerField *burrowers, const TileMap *map, uint32_t seed, int first_col, int last_col,
                    const PenguinField *walkers)
{
    burrowers_clear(burrowers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xB0220EEDu));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, BURROWER_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        int row;
        if (!cane_spot_is_good(map, col, &row) || near_a_walker(walkers, ((float)col + 0.5f) * (float)TILE_SIZE)) {
            col++;
            continue;
        }
        if (burrowers_add(burrowers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) },
                          seed)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, BURROWER_GAP_MIN_COLS, BURROWER_GAP_MAX_COLS), col, first_col, last_col);
    }
    return placed;
}

int burrowers_count(const BurrowerField *burrowers)
{
    int count = 0;
    for (int i = 0; i < MAX_BURROWERS; i++) {
        count += burrowers->items[i].active ? 1 : 0;
    }
    return count;
}

static float phase_length(BurrowerPhase phase)
{
    switch (phase) {
    case BURROWER_TREMBLE:
        return BURROWER_TREMBLE_TIME;
    case BURROWER_RISE:
        return BURROWER_RISE_TIME;
    case BURROWER_GRAB:
        return BURROWER_GRAB_TIME;
    case BURROWER_RETREAT:
        return BURROWER_RETREAT_TIME;
    case BURROWER_HIDDEN:
    default:
        return 0.0f;
    }
}

static void enter(Burrower *burrower, BurrowerPhase phase)
{
    burrower->phase = phase;
    burrower->time = 0.0f;
}

void burrowers_update(BurrowerField *burrowers, Vec2 feet, bool grounded)
{
    for (int i = 0; i < MAX_BURROWERS; i++) {
        Burrower *burrower = &burrowers->items[i];
        if (!burrower->active) {
            continue;
        }
        burrower->events = 0;
        bool thawed = false;
        if (freeze_tick(&burrower->frozen, &thawed)) {
            continue;                               /* in the ice, half out of the floor: nothing moves */
        }
        if (thawed) {
            burrower->events |= BURROWER_EVENT_THAWED;
        }
        burrower->time += TICK_DT;
        const float dx = feet.x - burrower->spot.x;
        const bool in_reach = grounded && fabsf(dx) <= BURROWER_REACH_PX && fabsf(feet.y - burrower->spot.y) < 6.0f;
        const bool done = burrower->time >= phase_length(burrower->phase);

        switch (burrower->phase) {
        case BURROWER_HIDDEN:
            if (in_reach && !burrower->in_reach && burrower->armed) {
                burrower->armed = false;            /* one visit, one roll */
                if (rng_percent(&burrower->rng, BURROWER_AMBUSH_PERCENT)) {
                    burrower->facing = dx >= 0.0f ? 1 : -1;
                    enter(burrower, BURROWER_TREMBLE);
                    burrower->events |= BURROWER_EVENT_TREMBLE;
                }
            }
            break;
        case BURROWER_TREMBLE:
            if (done) {
                enter(burrower, BURROWER_RISE);
                burrower->events |= BURROWER_EVENT_BURST;
                burrower->snapped = false;
            }
            break;
        case BURROWER_RISE:
            if (done) {
                enter(burrower, BURROWER_GRAB);
            }
            break;
        case BURROWER_GRAB:
            if (!burrower->snapped && burrower->time >= BURROWER_GRAB_TIME * 0.5f) {
                burrower->snapped = true;
                burrower->events |= BURROWER_EVENT_SNAP;
            }
            if (done) {
                enter(burrower, BURROWER_RETREAT);
            }
            break;
        case BURROWER_RETREAT:
        default:
            if (done) {
                enter(burrower, BURROWER_HIDDEN);
            }
            break;
        }
        /* Armed again once he has walked away from it (and it is back under the floor). */
        if (!in_reach && burrower->phase == BURROWER_HIDDEN) {
            burrower->armed = true;
        }
        burrower->in_reach = in_reach;
    }
}

BurrowerPose burrower_pose(const Burrower *burrower)
{
    BurrowerPose pose = { 0.0f, 0.0f, false, 0.0f };
    const float length = phase_length(burrower->phase);
    const float u = length > 0.0f ? clampf(burrower->time / length, 0.0f, 1.0f) : 0.0f;
    switch (burrower->phase) {
    case BURROWER_TREMBLE:
        pose.shake = 0.3f + 0.7f * u;
        break;
    case BURROWER_RISE:
        pose.out = BURROWER_RISE_PX * u;
        pose.lean = 2.0f * u;
        pose.shake = 1.0f - u;
        break;
    case BURROWER_GRAB: {
        pose.out = BURROWER_RISE_PX;
        pose.jaws_open = u < 0.5f;
        pose.lean = 3.0f + 5.0f * (u < 0.5f ? u * 2.0f : 1.0f);       /* the lunge, and a snap shut */
        break;
    }
    case BURROWER_RETREAT:
        pose.out = BURROWER_RISE_PX * (1.0f - u);
        pose.lean = 4.0f * (1.0f - u);
        break;
    case BURROWER_HIDDEN:
    default:
        break;
    }
    return pose;
}

Rect burrower_rect(const Burrower *burrower)
{
    const float out = burrower_pose(burrower).out;
    if ((burrower->phase != BURROWER_RISE && burrower->phase != BURROWER_GRAB) || out <= 0.0f) {
        return (Rect){ 0.0f, 0.0f, 0.0f, 0.0f };
    }
    return (Rect){ burrower->spot.x - BURROWER_WIDTH / 2.0f + (float)burrower->facing * 2.0f, burrower->spot.y - out,
                   BURROWER_WIDTH, out };
}

int burrowers_strike(BurrowerField *burrowers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_BURROWERS; i++) {
        Burrower *burrower = &burrowers->items[i];
        const Rect box = burrower_rect(burrower);
        if (!burrower->active || box.w <= 0.0f || !rect_overlaps(box, area)) {
            continue;
        }
        enter(burrower, BURROWER_RETREAT);
        burrower->frozen = 0.0f;
        burrower->events |= BURROWER_EVENT_STRUCK;
        count++;
    }
    return count;
}

int burrowers_freeze(BurrowerField *burrowers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_BURROWERS; i++) {
        Burrower *burrower = &burrowers->items[i];
        const Rect box = burrower_rect(burrower);
        if (!burrower->active || box.w <= 0.0f || !rect_overlaps(box, area)) {
            continue;
        }
        if (freeze_start(&burrower->frozen)) {
            burrower->events |= BURROWER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int burrowers_touching(const BurrowerField *burrowers, Rect body)
{
    for (int i = 0; i < MAX_BURROWERS; i++) {
        const Burrower *burrower = &burrowers->items[i];
        const Rect box = burrower_rect(burrower);
        if (burrower->active && box.w > 0.0f && burrower->frozen <= 0.0f && rect_overlaps(box, body)) {
            return i;
        }
    }
    return -1;
}
