/*
 * sniper.[ch] - The Icing Snipers of Gingerbread Village (see sniper.h).
 */
#include "npc/sniper.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define SNIPER_STREAM 0x51A1E4B3u
#define MUZZLE_AHEAD  7.0f      /* px in front of its middle */
#define MUZZLE_UP     15.0f     /* px above its feet */

void snipers_clear(SniperField *snipers)
{
    memset(snipers, 0, sizeof *snipers);
}

bool snipers_add(SniperField *snipers, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_SNIPERS; i++) {
        Sniper *sniper = &snipers->items[i];
        if (sniper->active) {
            continue;
        }
        memset(sniper, 0, sizeof *sniper);
        Rng rng;
        rng_seed(&rng, rng_hash(seed ^ SNIPER_STREAM));
        sniper->active = true;
        sniper->state = SNIPER_WATCHING;
        sniper->feet = feet;
        sniper->facing = (int)facing;
        sniper->gap = SNIPER_FIRE_GAP * (float)(100 + rng_range(&rng, -SNIPER_GAP_SPREAD_PERCENT, SNIPER_GAP_SPREAD_PERCENT)) / 100.0f;
        sniper->countdown = SNIPER_FIRST_DELAY;
        sniper->recoil = SNIPER_RECOIL_TIME;
        return true;
    }
    return false;
}

Rect sniper_rect(const Sniper *sniper)
{
    return (Rect){ sniper->feet.x - SNIPER_WIDTH / 2.0f, sniper->feet.y - SNIPER_HEIGHT, SNIPER_WIDTH, SNIPER_HEIGHT };
}

/* ---- Placement ---------------------------------------------------------- */

/* The row of the topmost solid tile in `col` and whether it is a brick (a roof or a ledge), or -1 when there is none. */
static int top_row(const TileMap *map, int col, bool *brick)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType type = tilemap_get(map, col, row);
        if (tile_type_is_solid(type)) {
            *brick = type == TILE_BRICK;
            return row;
        }
    }
    return -1;
}

static bool perch_is_good(const TileMap *map, int col, int *surface)
{
    const int half = SNIPER_PERCH_COLS / 2;
    bool brick;
    const int row = top_row(map, col, &brick);
    if (row < SNIPER_AIR_ROWS || !brick) {
        return false;
    }
    for (int dc = -half; dc <= half; dc++) {
        bool other;
        if (top_row(map, col + dc, &other) != row || !other) {
            return false;
        }
        for (int up = 1; up <= SNIPER_AIR_ROWS; up++) {
            if (tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int snipers_place(SniperField *snipers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    snipers_clear(snipers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SNIPER_STREAM));
    int placed = 0;
    int col = first_col + SNIPER_FIRST_FROM_COL;
    while (col <= last_col && placed < MAX_SNIPERS) {
        int row;
        if (!perch_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (snipers_add(snipers, feet, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, SNIPER_GAP_MIN_COLS, SNIPER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static bool in_range(const Sniper *sniper, Vec2 target_feet)
{
    const float dx = target_feet.x - sniper->feet.x;
    const float dy = target_feet.y - sniper->feet.y;
    return fabsf(dx) <= SNIPER_RANGE_PX && dy >= -SNIPER_RANGE_UP_PX && dy <= SNIPER_RANGE_DOWN_PX;
}

static void lob(SniperField *snipers, const Sniper *sniper, Vec2 target_feet)
{
    for (int i = 0; i < MAX_ICING_BLOBS; i++) {
        IcingBlob *blob = &snipers->blobs[i];
        if (blob->active) {
            continue;
        }
        const Vec2 muzzle = { sniper->feet.x + (float)sniper->facing * MUZZLE_AHEAD, sniper->feet.y - MUZZLE_UP };
        const float dx = target_feet.x - muzzle.x;
        const float dy = target_feet.y - 4.0f - muzzle.y;
        const float flight = clampf(fabsf(dx) / ICING_BLOB_SPEED_X, ICING_BLOB_FLIGHT_MIN, ICING_BLOB_FLIGHT_MAX);
        memset(blob, 0, sizeof *blob);
        blob->active = true;
        blob->pos = muzzle;
        blob->vel = (Vec2){ dx / flight, (dy - 0.5f * ICING_BLOB_GRAVITY * flight * flight) / flight };
        return;
    }
}

static void update_sniper(SniperField *snipers, Sniper *sniper, Vec2 target_feet)
{
    sniper->events = 0;
    bool thawed = false;
    if (freeze_tick(&sniper->frozen, &thawed)) {
        return;                                     /* in the ice: nothing moves */
    }
    if (thawed) {
        sniper->events |= SNIPER_EVENT_THAWED;
    }
    if (sniper->state == SNIPER_FLUNG) {
        sniper->active = fling_step(&sniper->fly, &sniper->timer, snipers->screen);
        sniper->feet = (Vec2){ sniper->fly.pos.x + SNIPER_WIDTH / 2.0f, sniper->fly.pos.y + SNIPER_HEIGHT };
        return;
    }
    sniper->recoil = minf(sniper->recoil + TICK_DT, SNIPER_RECOIL_TIME);
    if (!in_range(sniper, target_feet)) {
        sniper->countdown = SNIPER_FIRST_DELAY;     /* it starts afresh when he comes back */
        return;
    }
    sniper->facing = target_feet.x < sniper->feet.x ? -1 : 1;
    sniper->countdown -= TICK_DT;
    if (sniper->countdown <= 0.0f) {
        lob(snipers, sniper, target_feet);
        sniper->countdown = sniper->gap;
        sniper->recoil = 0.0f;
        sniper->events |= SNIPER_EVENT_FIRE;
    }
}

static void add_patch(SniperField *snipers, float x, float y)
{
    int oldest = 0;
    for (int i = 0; i < MAX_STICKY_PATCHES; i++) {
        const StickyPatch *patch = &snipers->patches[i];
        if (!patch->active) {
            oldest = i;
            break;
        }
        if (patch->life < snipers->patches[oldest].life) {
            oldest = i;
        }
    }
    snipers->patches[oldest] = (StickyPatch){ true, x, y, STICKY_PATCH_SECONDS };
}

/* Flies a blob one tick: true when it landed on `body`. */
static bool fly_blob(SniperField *snipers, IcingBlob *blob, const TileMap *map, Rect body)
{
    blob->events = 0;
    if (blob->dead) {
        blob->active = false;
        return false;
    }
    blob->age += TICK_DT;
    blob->vel.y += ICING_BLOB_GRAVITY * TICK_DT;
    blob->pos.x += blob->vel.x * TICK_DT;
    blob->pos.y += blob->vel.y * TICK_DT;
    const Rect box = { blob->pos.x - ICING_BLOB_SIZE / 2.0f, blob->pos.y - ICING_BLOB_SIZE / 2.0f, ICING_BLOB_SIZE, ICING_BLOB_SIZE };
    if (rect_overlaps(box, body)) {
        blob->dead = true;
        blob->events |= BLOB_EVENT_STUCK;
        return true;
    }
    const int col = (int)floorf(blob->pos.x / (float)TILE_SIZE);
    const int row = (int)floorf(blob->pos.y / (float)TILE_SIZE);
    if (tilemap_is_solid(map, col, row)) {
        blob->dead = true;
        blob->events |= BLOB_EVENT_SPLAT;
        if (blob->vel.y > 0.0f && !tilemap_is_solid(map, col, row - 1)) {       /* it came down on a surface: a patch of icing stays */
            add_patch(snipers, blob->pos.x, (float)(row * TILE_SIZE));
        }
    } else if (blob->age > ICING_BLOB_LIFE || blob->pos.y > tilemap_pixel_height(map)) {
        blob->active = false;                           /* lost in the dark of a pit, or too long in the air */
    }
    return false;
}

int snipers_update(SniperField *snipers, const TileMap *map, Vec2 target_feet, Rect body)
{
    for (int i = 0; i < MAX_SNIPERS; i++) {
        if (snipers->items[i].active) {
            update_sniper(snipers, &snipers->items[i], target_feet);
        }
    }
    int stuck = 0;
    for (int i = 0; i < MAX_ICING_BLOBS; i++) {
        if (snipers->blobs[i].active) {
            stuck += fly_blob(snipers, &snipers->blobs[i], map, body) ? 1 : 0;
        }
    }
    for (int i = 0; i < MAX_STICKY_PATCHES; i++) {
        StickyPatch *patch = &snipers->patches[i];
        patch->life -= TICK_DT;
        patch->active = patch->active && patch->life > 0.0f;
    }
    return stuck;
}

static bool can_be_hit(const Sniper *sniper, Rect area)
{
    return sniper->active && sniper->state == SNIPER_WATCHING && rect_overlaps(sniper_rect(sniper), area);
}

int snipers_strike(SniperField *snipers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_SNIPERS; i++) {
        Sniper *sniper = &snipers->items[i];
        if (!can_be_hit(sniper, area)) {
            continue;
        }
        const int dir = sniper->feet.x < area.x + area.w / 2.0f ? -1 : 1;          /* away from the blow */
        sniper->state = SNIPER_FLUNG;
        sniper->timer = 0.0f;
        sniper->frozen = 0.0f;
        sniper->fly = (Body){ .pos = { sniper->feet.x - SNIPER_WIDTH / 2.0f, sniper->feet.y - SNIPER_HEIGHT }, .size = { SNIPER_WIDTH, SNIPER_HEIGHT },
                              .vel = fling_launch(sniper->feet.x, dir, snipers->screen) };
        sniper->events |= SNIPER_EVENT_STRUCK;
        count++;
    }
    return count;
}

int snipers_freeze(SniperField *snipers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_SNIPERS; i++) {
        Sniper *sniper = &snipers->items[i];
        if (can_be_hit(sniper, area) && freeze_start(&sniper->frozen)) {
            sniper->events |= SNIPER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int snipers_touching(const SniperField *snipers, Rect body)
{
    for (int i = 0; i < MAX_SNIPERS; i++) {
        const Sniper *sniper = &snipers->items[i];
        if (can_be_hit(sniper, body) && sniper->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

bool snipers_patch_touching(const SniperField *snipers, Rect body)
{
    for (int i = 0; i < MAX_STICKY_PATCHES; i++) {
        const StickyPatch *patch = &snipers->patches[i];
        const Rect area = { patch->x - STICKY_PATCH_WIDTH / 2.0f, patch->y - 3.0f, STICKY_PATCH_WIDTH, 3.0f };
        if (patch->active && rect_overlaps(area, body)) {
            return true;
        }
    }
    return false;
}

int snipers_count(const SniperField *snipers)
{
    int count = 0;
    for (int i = 0; i < MAX_SNIPERS; i++) {
        count += snipers->items[i].active ? 1 : 0;
    }
    return count;
}

int snipers_blobs_flying(const SniperField *snipers)
{
    int count = 0;
    for (int i = 0; i < MAX_ICING_BLOBS; i++) {
        count += snipers->blobs[i].active && !snipers->blobs[i].dead ? 1 : 0;
    }
    return count;
}

SniperPose sniper_pose(const Sniper *sniper)
{
    return (SniperPose){ sniper->facing,
                         1.0f - clampf(sniper->recoil / SNIPER_RECOIL_TIME, 0.0f, 1.0f),
                         freeze_amount(sniper->frozen) };
}
