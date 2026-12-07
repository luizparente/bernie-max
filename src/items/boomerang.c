#include "items/boomerang.h"

#include <math.h>
#include <string.h>

#include "items/candycane.h"
#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define PI_F 3.14159265358979323846f

/* Rows of open air it needs above the stone it is stuck in. */
#define BOOMERANG_AIR_ROWS 3

/* ---- The one stuck in the snow ------------------------------------------- */

void boomerang_pickup_set(BoomerangPickup *item, Vec2 base, bool flipped,
                          float tilt)
{
    const float limit = BOOMERANG_MAX_TILT_DEGREES;
    *item = (BoomerangPickup){ true, base, flipped,
                               fminf(fmaxf(tilt, -limit), limit) };
}

bool boomerang_pickup_place(BoomerangPickup *item, const TileMap *map,
                            uint32_t seed, int first_col, int last_col)
{
    memset(item, 0, sizeof *item);
    if (last_col < first_col) {
        return false;
    }

    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xB00AE4A9u));
    const int span = last_col - first_col + 1;
    const int start = rng_range(&rng, 0, span - 1);
    const bool flipped = rng_percent(&rng, 50);
    const float tilt = rng_float(&rng, -BOOMERANG_MAX_TILT_DEGREES,
                                 BOOMERANG_MAX_TILT_DEGREES);
    const float jitter = rng_float(&rng, -2.0f, 2.0f);

    /* From the random column on, wrapping round the range: the first good one. */
    for (int i = 0; i < span; i++) {
        const int col = first_col + (start + i) % span;
        int row;
        if (cane_spot_is_good(map, col, &row)) {
            boomerang_pickup_set(item,
                                 (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE +
                                             jitter,
                                         (float)(row * TILE_SIZE) },
                                 flipped, tilt);
            return true;
        }
    }
    return false;
}

/* Open air above and a stone to stand on: a spot on a platform for it. */
static bool stone_spot_is_good(const TileMap *map, int col, int row)
{
    if (col < 0 || col >= map->cols || row - BOOMERANG_AIR_ROWS < 0) {
        return false;
    }
    const TileType stone = tilemap_get(map, col, row);
    if (stone != TILE_BRICK && stone != TILE_PRESENT) {
        return false;
    }
    for (int up = 1; up <= BOOMERANG_AIR_ROWS; up++) {
        if (tilemap_get(map, col, row - up) != TILE_EMPTY) {
            return false;
        }
    }
    return true;
}

/* The columns beside snowman `sm` it could stand in: those far off first. */
static int spots_beside(const TileMap *map, const Snowman *sm, int row, bool far,
                        int cols[2])
{
    const int col = (int)(sm->base.x / (float)TILE_SIZE);
    const int away = far ? BOOMERANG_BESIDE_COLS : 1;
    int count = 0;
    for (int side = -1; side <= 1; side += 2) {
        if (stone_spot_is_good(map, col + side * away, row)) {
            cols[count++] = col + side * away;
        }
    }
    return count;
}

bool boomerang_pickup_place_by_snowman(BoomerangPickup *item, TileMap *map,
                                       const SnowmanField *snowmen,
                                       uint32_t seed, int first_col,
                                       int last_col)
{
    memset(item, 0, sizeof *item);

    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xB00AE4A9u));

    /* The snowmen in range that have room beside them. */
    int candidates[MAX_SNOWMEN];
    int count = 0;
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        const Snowman *sm = &snowmen->items[i];
        if (!sm->active) {
            continue;
        }
        const int col = (int)(sm->base.x / (float)TILE_SIZE);
        const int row = (int)(sm->base.y / (float)TILE_SIZE);
        int spots[2];
        if (col >= first_col && col <= last_col &&
            (spots_beside(map, sm, row, true, spots) > 0 ||
             spots_beside(map, sm, row, false, spots) > 0)) {
            candidates[count++] = i;
        }
    }
    if (count == 0) {
        return false;
    }

    const Snowman *sm = &snowmen->items[candidates[rng_range(&rng, 0, count - 1)]];
    const int row = (int)(sm->base.y / (float)TILE_SIZE);
    int spots[2];
    int found = spots_beside(map, sm, row, true, spots);
    if (found == 0) {
        found = spots_beside(map, sm, row, false, spots);
    }
    const int col = spots[rng_range(&rng, 0, found - 1)];
    const bool flipped = rng_percent(&rng, 50);
    const float tilt = rng_float(&rng, -BOOMERANG_MAX_TILT_DEGREES,
                                 BOOMERANG_MAX_TILT_DEGREES);
    const float jitter = rng_float(&rng, -1.5f, 1.5f);

    tilemap_set(map, col, row, TILE_BRICK);
    boomerang_pickup_set(item,
                         (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE + jitter,
                                 (float)(row * TILE_SIZE) },
                         flipped, tilt);
    return true;
}

Rect boomerang_pickup_rect(const BoomerangPickup *item)
{
    return (Rect){ item->base.x - BOOMERANG_GRAB_WIDTH / 2.0f,
                   item->base.y - BOOMERANG_HEIGHT, BOOMERANG_GRAB_WIDTH,
                   BOOMERANG_HEIGHT };
}

bool boomerang_pickup_touching(const BoomerangPickup *item, Rect body)
{
    return item->active && rect_overlaps(boomerang_pickup_rect(item), body);
}

/* ---- In the air ------------------------------------------------------------ */

Vec2 boomerang_curve(float u, int dir)
{
    const float x = BOOMERANG_RANGE * sinf(PI_F * u);
    const float rise = BOOMERANG_LIFT * sinf(PI_F * powf(u, BOOMERANG_LIFT_SKEW));
    return (Vec2){ (float)dir * x, -rise };
}

/* Where the whole thing is at progress `u`, drawn toward `hand` as it goes. */
static Vec2 position_at(const Boomerang *b, float u, Vec2 hand)
{
    const Vec2 curve = boomerang_curve(u, b->dir);
    const float home = powf(u, BOOMERANG_HOMING_POWER);
    return (Vec2){
        b->origin.x + curve.x + home * (hand.x - b->origin.x),
        b->origin.y + curve.y + home * (hand.y - b->origin.y)
    };
}

void boomerang_launch(Boomerang *boomerang, Vec2 origin, int dir)
{
    memset(boomerang, 0, sizeof *boomerang);
    boomerang->flying = true;
    boomerang->dir = dir < 0 ? -1 : 1;
    boomerang->origin = origin;
    boomerang->pos = origin;
    boomerang->events = BOOMERANG_EVENT_LAUNCHED;
    boomerang->fresh = true;
}

Rect boomerang_rect(const Boomerang *boomerang)
{
    return (Rect){ boomerang->pos.x - BOOMERANG_SIZE / 2.0f,
                   boomerang->pos.y - BOOMERANG_SIZE / 2.0f,
                   BOOMERANG_SIZE, BOOMERANG_SIZE };
}

int boomerang_heading(const Boomerang *boomerang)
{
    return boomerang->u < 0.5f ? boomerang->dir : -boomerang->dir;
}

/* Most tiles it can touch at once. */
#define MAX_BROKEN_PER_PASS 6

/* Breaks the presents it is touching; returns how many. */
static int break_presents(TileMap *map, DebrisPool *debris, Rect area)
{
    TileCell broken[MAX_BROKEN_PER_PASS];
    const int count = tilemap_break_in_rect(map, area, broken,
                                            MAX_BROKEN_PER_PASS);
    for (int i = 0; i < count && i < MAX_BROKEN_PER_PASS; i++) {
        debris_burst_tile(debris, broken[i].col, broken[i].row,
                          broken[i].type);
    }
    return count;
}

void boomerang_update(Boomerang *boomerang, Vec2 hand, TileMap *map,
                      DebrisPool *debris, PenguinField *penguins)
{
    if (boomerang->fresh) {
        /* The tick it was thrown in: whoever watches sees the launch first. */
        boomerang->fresh = false;
        return;
    }
    boomerang->events &= (uint8_t)~(BOOMERANG_EVENT_LAUNCHED |
                                    BOOMERANG_EVENT_TURNED |
                                    BOOMERANG_EVENT_CLINK |
                                    BOOMERANG_EVENT_HIT |
                                    BOOMERANG_EVENT_CAUGHT);
    if (!boomerang->flying) {
        return;
    }

    const float before = boomerang->u;
    boomerang->u = minf(boomerang->u + TICK_DT / BOOMERANG_FLIGHT_TIME, 1.0f);
    boomerang->spin = fmodf(boomerang->spin + (float)boomerang->dir *
                            BOOMERANG_SPIN_DEGREES * TICK_DT, 360.0f);
    if (boomerang->spin < 0.0f) {
        boomerang->spin += 360.0f;
    }
    if (before < 0.5f && boomerang->u >= 0.5f) {
        boomerang->events |= BOOMERANG_EVENT_TURNED;
    }

    /* A leftover jump from a wall eases away. */
    const float ease = minf(TICK_DT / BOOMERANG_BOUNCE_SMOOTH, 1.0f);
    boomerang->snap.x -= boomerang->snap.x * ease;
    boomerang->snap.y -= boomerang->snap.y * ease;

    Vec2 at = position_at(boomerang, boomerang->u, hand);
    boomerang->pos = (Vec2){ at.x + boomerang->snap.x, at.y + boomerang->snap.y };

    /* Presents are broken wherever it goes; anything else solid turns it back
     * on the way out. */
    const Rect box = boomerang_rect(boomerang);
    const float pad = BOOMERANG_STRIKE_PAD;
    int hits = break_presents(map, debris,
                              (Rect){ box.x - pad, box.y - pad, box.w + 2.0f * pad,
                                      box.h + 2.0f * pad });
    if (boomerang->u < 0.5f && !boomerang->bounced &&
        tilemap_rect_is_blocked(map, box)) {
        /* Same place on the way back: x is the same either side of the turn. */
        const float mirrored = 1.0f - boomerang->u;
        const Vec2 back = position_at(boomerang, mirrored, hand);
        boomerang->snap = (Vec2){ boomerang->pos.x - back.x,
                                  boomerang->pos.y - back.y };
        boomerang->u = mirrored;
        boomerang->bounced = true;
        boomerang->events |= BOOMERANG_EVENT_CLINK | BOOMERANG_EVENT_TURNED;
    }

    if (penguins != NULL) {
        hits += penguins_strike(penguins, boomerang_rect(boomerang),
                               boomerang_heading(boomerang));
    }
    if (hits > 0) {
        boomerang->events |= BOOMERANG_EVENT_HIT;
    }

    /* Home: at the end of the flight, or early if it flies into his hand. */
    const float dx = boomerang->pos.x - hand.x;
    const float dy = boomerang->pos.y - hand.y;
    if (boomerang->u >= 1.0f ||
        (boomerang->u >= BOOMERANG_CATCH_FROM &&
         dx * dx + dy * dy <= BOOMERANG_CATCH_REACH * BOOMERANG_CATCH_REACH)) {
        boomerang->flying = false;
        boomerang->pos = hand;
        boomerang->events |= BOOMERANG_EVENT_CAUGHT;
    }
}
