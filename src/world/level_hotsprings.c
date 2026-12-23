/*
 * level_hotsprings.c - The Hot Springs' walk (see level_hotsprings.h). Every gap is one he can jump (HOT_POOL_MAX_COLS), every step up is two rows at the most, and nothing is laid where it is in the way of
 * the one path: what needs the fan (the cave behind the curtain) is beside it.
 */
#include "world/level_hotsprings.h"

#include <stdbool.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/level_builder.h"
#include "world/warp.h"

#define HOT_LAYOUT_STREAM  0x5B121465u
#define HOT_DRESS_STREAM   0x0DEC0B47u

typedef struct Trail {
    Level *level;
    const LevelParams *params;
    TileMap *map;
    Hotsprings *hot;
    Rng rng;                /* the ground */
    Rng dress;              /* what stands on it */
    int col;                /* the next column */
    int up;                 /* the floor's height in rows over the valley's */
} Trail;

static int row_of(const Trail *t)
{
    return BASE_SURFACE_ROW - t->up;
}

static float px(int col)
{
    return (float)(col * TILE_SIZE);
}

static float top_of(int row)
{
    return (float)(row * TILE_SIZE);
}

static void floor_tiles(Trail *t, int col, int cols, int row, TileType tile)
{
    for (int c = col; c < col + cols; c++) {
        for (int r = row; r < t->map->rows; r++) {
            tilemap_set(t->map, c, r, r == row ? tile : TILE_GROUND);
        }
    }
}

static void ground(Trail *t, int cols)
{
    floor_tiles(t, t->col, cols, row_of(t), TILE_GROUND);
    t->col += cols;
}

static void prop(Trail *t, HotPropKind kind, float x, float floor_y, int variant)
{
    (void)hot_props_add(&t->hot->props, kind, x, floor_y, variant);
}

/* The water at the bottom of a gap, and sometimes a bank of fog over it. */
static void water(Trail *t, int cols, int fog_percent)
{
    (void)hot_pools_add(&t->hot->pools, (Rect){ px(t->col), WATER_SURFACE_Y, px(cols), (float)SCREEN_H - WATER_SURFACE_Y + (float)TILE_SIZE });
    if (rng_percent(&t->dress, fog_percent)) {
        const float y = top_of(row_of(t)) - 34.0f;
        if (hot_fogs_add(&t->hot->pools, (Rect){ px(t->col) - HOT_FOG_OVERHANG_PX, y, px(cols) + 2.0f * HOT_FOG_OVERHANG_PX, 52.0f }) && rng_percent(&t->dress, 40)) {
            prop(t, HPROP_CHARM, px(t->col) + px(cols) / 2.0f, top_of(row_of(t)) - 26.0f, 0);      /* a charm hidden in it */
        }
    }
}

/* A gap of water he jumps, with bun coins over some of them. */
static void pool(Trail *t, int cols, int fog_percent)
{
    water(t, cols, fog_percent);
    if (rng_percent(&t->dress, 35)) {
        for (int c = 0; c < cols; c++) {
            prop(t, HPROP_BUN, px(t->col + c) + 8.0f, top_of(row_of(t)) - (c == cols / 2 ? 44.0f : 36.0f), 0);
        }
    }
    t->col += cols;
}

/* A wide pool crossed by stepping stones; a floating log bobs in the first stretch of some (a second way over: the stones never fail). */
static void stones(Trail *t, int count, bool logs)
{
    for (int i = 0; i < count; i++) {
        if (logs && i == 0 && t->up == 0 && rng_percent(&t->dress, 80)) {
            const float y = WATER_SURFACE_Y - 3.0f;
            water(t, HOT_POOL_MAX_COLS, 0);
            if (rng_percent(&t->dress, 50)) {                       /* a log that drifts across... */
                (void)movers_add(&t->hot->movers, MOVER_CATWALK, (Vec2){ px(t->col), y }, (Vec2){ px(t->col) + px(HOT_POOL_MAX_COLS) - 30.0f, y }, 30.0f, rng_float(&t->dress, 0.0f, MOVER_CATWALK_PERIOD));
            } else {                                                /* ...or a raft that bobs where it is */
                const float at = px(t->col) + (px(HOT_POOL_MAX_COLS) - 30.0f) / 2.0f;
                (void)movers_add(&t->hot->movers, MOVER_LIFT, (Vec2){ at, y - 5.0f }, (Vec2){ at, y }, 30.0f, rng_float(&t->dress, 0.0f, MOVER_LIFT_PERIOD));
            }
            t->col += HOT_POOL_MAX_COLS;
        } else {
            pool(t, HOT_POOL_MIN_COLS, 0);
        }
        ground(t, HOT_STONE_COLS);
    }
    pool(t, HOT_POOL_MIN_COLS, 0);
}

/* Crumbling planks over a pool: they fall CRUMBLE_SECONDS after the first step on each. */
static void planks(Trail *t, int cols)
{
    water(t, cols, 25);
    for (int c = 0; c < cols; c++) {
        tilemap_set(t->map, t->col + c, row_of(t), TILE_THIN_ICE);
    }
    t->col += cols;
}

/* A wooden or bamboo bridge (one-way planks) over a long drop. */
static void bridge(Trail *t, int cols)
{
    water(t, cols, 70);
    for (int c = 0; c < cols; c++) {
        tilemap_set(t->map, t->col + c, row_of(t), TILE_SHELF);
    }
    for (int c = 1; c < cols; c += 2) {
        if (rng_percent(&t->dress, 45)) {
            prop(t, HPROP_BUN, px(t->col + c) + 8.0f, top_of(row_of(t)) - 30.0f, 0);
        }
    }
    t->col += cols;
}

/* A flat stretch with one thing to see to on it. */
typedef enum Feature { PLAIN, DECK, WET, ROCKS, VENT, JET, DRIP, LEDGE, PERCH } Feature;

static void flat(Trail *t, Feature feature, int cols)
{
    const int first = t->col, row = row_of(t);
    ground(t, cols);
    const float mid = px(first) + px(cols) / 2.0f, y = top_of(row);
    switch (feature) {
    case DECK:                                      /* a wooden deck (or a bamboo ledge) two rows up, with coins on it */
        for (int c = 2; c < cols - 2; c++) {
            tilemap_set(t->map, first + c, row - 3, TILE_SHELF);
            if (c % 2 == 0) {
                prop(t, HPROP_BUN, px(first + c) + 8.0f, top_of(row - 3) - 12.0f, 0);
            }
        }
        break;
    case WET:                                       /* wet stone: he slides */
        for (int c = 1; c < cols - 1; c++) {
            tilemap_set(t->map, first + c, row, TILE_ICE);
        }
        prop(t, HPROP_FOOTPRINTS, mid, y, 0);
        break;
    case ROCKS:
        (void)spikes_add(&t->hot->spikes, (Vec2){ px(first + cols / 2), y }, 1, 0);
        break;
    case VENT:
        for (int i = 1; i <= (cols >= 10 ? 2 : 1); i++) {       /* two on a long stretch, well apart */
            (void)steams_add(&t->hot->vents, (Vec2){ px(first) + px(cols) * (float)i / (cols >= 10 ? 3.0f : 2.0f), y }, rng_float(&t->dress, 0.0f, STEAM_PERIOD), false);
        }
        break;
    case JET:
        for (int i = 1; i <= (cols >= 10 ? 2 : 1); i++) {
            (void)geysers_add(&t->hot->geysers, px(first) + px(cols) * (float)i / (cols >= 10 ? 3.0f : 2.0f), y, rng_float(&t->dress, 0.0f, GEYSER_REST_TIME));
        }
        break;
    case DRIP:                                      /* a plank gallery on red posts, up a rope ladder (it is too high to jump to), with snowmelt and bamboo spouts hanging from it */
        if (row - 5 >= 1) {
            for (int r = row - 6; r < row; r++) {                   /* (a ladder stands a tile above its ledge, or he cannot step off it) */
                tilemap_set(t->map, first + 1, r, TILE_LADDER);
            }
            for (int c = 2; c < cols - 2; c++) {
                tilemap_set(t->map, first + c, row - 5, TILE_SHELF);
                if (c % 2 == 0) {
                    (void)icicles_add(&t->hot->drips, px(first + c) + 8.0f, top_of(row - 5) + HOT_DECK_THICK_PX, rng_percent(&t->dress, 70), rng_range(&t->dress, 0, 2));
                }
            }
        }
        break;
    case LEDGE:                                     /* a rope ladder up to a ledge of coins */
        if (row - 5 >= 1) {
            for (int r = row - 5; r < row; r++) {                   /* (one tile above the ledge) */
                tilemap_set(t->map, first + 1, r, TILE_LADDER);
            }
            for (int c = 2; c < cols - 1; c++) {
                tilemap_set(t->map, first + c, row - 4, TILE_SHELF);
                prop(t, HPROP_BUN, px(first + c) + 8.0f, top_of(row - 4) - 12.0f, 0);
            }
        }
        break;
    case PERCH:                                     /* a lift of bamboo the geyser under it throws up to a ledge of coins (optional) */
        if (row - 5 >= 1) {
            (void)movers_add(&t->hot->movers, MOVER_PISTON, (Vec2){ px(first + 2), y - MOVER_THICK }, (Vec2){ px(first + 2), top_of(row - 3) }, 30.0f, rng_float(&t->dress, 0.0f, MOVER_PISTON_PERIOD));
            for (int c = 5; c < cols - 1; c++) {
                tilemap_set(t->map, first + c, row - 4, TILE_SHELF);
                prop(t, HPROP_BUN, px(first + c) + 8.0f, top_of(row - 4) - 12.0f, 0);
            }
        }
        break;
    case PLAIN:
    default:
        break;
    }
}

/* Something of the springs standing on the flat stretch just laid: `kinds` is this part's furniture. */
static void furnish(Trail *t, int first, int cols, const HotPropKind *kinds, int count, int percent)
{
    if (cols < 5 || !rng_percent(&t->dress, percent)) {
        return;
    }
    const HotPropKind kind = kinds[rng_range(&t->dress, 0, count - 1)];
    int at = first + rng_range(&t->dress, 1, cols - 2);
    at += tilemap_get(t->map, at, row_of(t) - 1) == TILE_LADDER ? 1 : 0;       /* never in front of a ladder's foot */
    prop(t, kind, px(at) + 8.0f, top_of(row_of(t)), rng_range(&t->dress, 0, 1));
}

static int between(Trail *t, int lo, int hi)
{
    return rng_range(&t->rng, lo, hi);
}

/* A flat stretch's length: the difficulty's, plus what this part adds (hazards come closer together as it rises). */
static int flat_cols(Trail *t, int more)
{
    return between(t, t->params->flat_min_cols, t->params->flat_max_cols) + more;
}

static void trail_part(Trail *t, int end)
{
    static const HotPropKind k_kinds[] = { HPROP_PINE, HPROP_PINE, HPROP_SIGN, HPROP_CAIRN, HPROP_FLAG };
    while (t->col < end) {
        const int cols = flat_cols(t, 1), first = t->col, roll = between(t, 0, 99);
        flat(t, roll < 12 ? VENT : (roll < 24 ? DECK : (roll < 36 ? DRIP : PLAIN)), cols);
        furnish(t, first, cols, k_kinds, 5, 75);
        if (t->up > 0 && between(t, 0, 99) < 45) {
            t->up--;                                            /* downhill */
        } else if (between(t, 0, 99) < 25) {
            pool(t, HOT_POOL_MIN_COLS, 30);
        }
    }
    t->up = 0;
}

static void terraces_part(Trail *t, int end)
{
    static const HotPropKind k_kinds[] = { HPROP_BUCKET, HPROP_LADLE, HPROP_TOWELS, HPROP_SPOUT, HPROP_BAMBOO, HPROP_BATHHOUSE, HPROP_SIGN };
    while (t->col < end) {
        const int cols = flat_cols(t, 0), first = t->col, roll = between(t, 0, 99);
        flat(t, roll < 22 ? DECK : (roll < 36 ? WET : (roll < 46 ? DRIP : (roll < 56 ? VENT : PLAIN))), cols);
        furnish(t, first, cols, k_kinds, 7, 85);
        const int next = between(t, 0, 99);
        if (next < 45) {                                        /* stepped pools */
            pool(t, between(t, HOT_POOL_MIN_COLS, HOT_POOL_MAX_COLS), 45);
        } else if (next < 60) {
            planks(t, between(t, 3, 5));
        }
        const int step = between(t, 0, 99);
        if (step < 25 && t->up < 2 && next >= 60) {
            t->up += 1;
        } else if (step < 50 && t->up > 0) {
            t->up -= 1;
        }
    }
    t->up = 0;
}

static void geyser_part(Trail *t, int end)
{
    static const HotPropKind k_kinds[] = { HPROP_CAIRN, HPROP_FLAG, HPROP_SIGN, HPROP_BUCKET };
    int beat = 0;
    while (t->col < end) {
        const int cols = flat_cols(t, 2), first = t->col, roll = between(t, 0, 99);
        const Feature feature = beat % 2 == 0 ? (beat % 4 == 0 ? JET : VENT) : (roll < 30 ? ROCKS : (roll < 55 ? PERCH : (roll < 75 ? WET : JET)));
        flat(t, feature, cols);
        if (feature == PLAIN || feature == WET) {
            furnish(t, first, cols, k_kinds, 4, 60);
        }
        const int next = between(t, 0, 99);
        if (next < 40) {
            stones(t, between(t, 2, 3), true);
        } else if (next < 60) {
            pool(t, between(t, HOT_POOL_MIN_COLS, HOT_POOL_MAX_COLS), 20);
        }
        beat++;
    }
}

/* A pipe two tiles square standing on the floor at column `col`; returns the middle of its foot. */
static Vec2 pipe(Trail *t, int col, int row)
{
    const Vec2 at = { px(col + 1), top_of(row) };
    warp_stamp_pipe(t->map, at);
    prop(t, HPROP_PIPE, at.x, at.y, 0);
    return at;
}

/* The mass of rock the cave spring is in: the path climbs over it (ledges of bamboo at its foot); the steam curtain at its mouth parts only to the Crane Fan, and behind it the five baby monkeys wait.
 * Deeper in, sealed off, the coin room the bamboo pipes lead to. */
static void cave_part(Trail *t, Vec2 entry_pipe, Vec2 back_pipe)
{
    HotLayout *lay = &t->hot->layout;
    ground(t, 9);
    const int door = t->col;
    lay->cave_door_col = door;
    lay->cave_first = door + 1;
    lay->cave_last = door + HOT_CAVE_COLS;
    lay->room_first = lay->cave_last + 2;
    lay->room_last = lay->cave_last + 1 + HOT_ROOM_COLS;
    for (int c = 0; c < 3; c++) {
        tilemap_set(t->map, door - 3 + c, BASE_SURFACE_ROW - 3, TILE_SHELF);
    }
    tilemap_set(t->map, door - 6, BASE_SURFACE_ROW - 2, TILE_SHELF);
    tilemap_set(t->map, door - 5, BASE_SURFACE_ROW - 2, TILE_SHELF);
    t->up = HOT_CLIMB_MAX_ROWS;
    ground(t, lay->room_last + 2 - door);
    t->up = 0;
    const int roof = BASE_SURFACE_ROW - HOT_CAVE_ROWS;
    for (int r = roof; r < BASE_SURFACE_ROW; r++) {
        tilemap_set(t->map, door, r, TILE_GATE);              /* the curtain: unseen stone under the steam that hangs there (draw_hot_cave) */
        for (int c = lay->cave_first; c <= lay->cave_last; c++) {
            tilemap_set(t->map, c, r, TILE_EMPTY);
        }
        for (int c = lay->room_first; c <= lay->room_last; c++) {
            tilemap_set(t->map, c, r, TILE_EMPTY);
        }
    }
    t->hot->curtain = (HotBarrier){ .present = true, .col = door, .top_row = roof, .bottom_row = BASE_SURFACE_ROW - 1 };
    const float floor_y = top_of(BASE_SURFACE_ROW);
    prop(t, HPROP_CAVE, px(door) + 8.0f, floor_y, 0);
    for (int i = 0; i < 5; i++) {
        (void)villagers_add(&t->level->villagers, (Vec2){ px(lay->cave_first) + 14.0f + 30.0f * (float)i, floor_y }, i);
    }
    /* The bamboo gate shuts a nook of charms off; its lever box stands before it. */
    const int gate = lay->cave_last - 2;
    for (int r = roof; r < BASE_SURFACE_ROW; r++) {
        tilemap_set(t->map, gate, r, TILE_GATE);
    }
    t->hot->gate = (HotBarrier){ .present = true, .col = gate, .top_row = roof, .bottom_row = BASE_SURFACE_ROW - 1 };
    (void)valves_add(&t->hot->levers, (Vec2){ px(gate - 2) + 8.0f, floor_y - 10.0f }, HOT_GATE_GROUP, true);
    prop(t, HPROP_LEVER, px(gate - 2) + 8.0f, floor_y, 0);
    prop(t, HPROP_CHARM, px(gate + 1) + 8.0f, floor_y - 14.0f, 0);
    prop(t, HPROP_CHARM, px(gate + 2) + 8.0f, floor_y - 26.0f, 0);
    /* The pipes: in from the terraces to the room, and out of the room back to them. */
    const Vec2 room_exit = pipe(t, lay->room_first, BASE_SURFACE_ROW);
    const Vec2 room_entry = pipe(t, lay->room_last - 1, BASE_SURFACE_ROW);
    (void)warps_add(&t->level->workshop.warps, entry_pipe, room_exit, false);
    (void)warps_add(&t->level->workshop.warps, room_entry, back_pipe, false);
    for (int c = lay->room_first + 2; c < lay->room_last - 1; c++) {
        prop(t, HPROP_BUN, px(c) + 8.0f, floor_y - 14.0f, 0);
        prop(t, HPROP_BUN, px(c) + 8.0f, floor_y - 34.0f, 0);
    }
}

static void cliffs_part(Trail *t, int end)
{
    static const HotPropKind k_kinds[] = { HPROP_PINE, HPROP_BAMBOO, HPROP_CAIRN, HPROP_FLAG, HPROP_SIGN };
    int beat = 0;
    while (t->col < end) {
        const int cols = flat_cols(t, 0), first = t->col, roll = between(t, 0, 99);
        flat(t, roll < 18 ? LEDGE : (roll < 36 ? DRIP : (roll < 48 ? ROCKS : PLAIN)), cols);
        furnish(t, first, cols, k_kinds, 5, 60);
        if (beat % 3 == 1) {                                    /* a wide patch of fog over the walkway */
            (void)hot_fogs_add(&t->hot->pools, (Rect){ px(first), top_of(row_of(t)) - 62.0f, px(10), 72.0f });
            prop(t, HPROP_CHARM, px(first + 5), top_of(row_of(t)) - 30.0f, 0);
        }
        const int next = between(t, 0, 99);
        const bool climbs = t->up < HOT_CLIMB_MAX_ROWS && (t->up < 2 || next % 2 == 0);
        const int rise = climbs ? mini(between(t, 1, 2), HOT_CLIMB_MAX_ROWS - t->up) : -mini(between(t, 1, 2), t->up);
        if (next < 30) {
            bridge(t, between(t, 5, 8));
        } else if (next < 70) {
            t->up += rise;                                      /* a gap with the far ledge a step up or down */
            pool(t, HOT_POOL_MIN_COLS, 55);
        } else {
            t->up += rise;
        }
        beat++;
    }
}

/* The lookout: a flat crest a climb above the valley, the pole, and flat floor beyond it for the glimpse of what comes next. */
static void lookout_part(Trail *t, int length)
{
    ground(t, 4);                                           /* a footing: the cliffs may have ended over water */
    while (t->up != HOT_LOOKOUT_ROWS) {
        t->up += clampi(HOT_LOOKOUT_ROWS - t->up, -2, 2);
        ground(t, 4);
    }
    t->hot->layout.splash_col = t->col;
    pool(t, HOT_POOL_MAX_COLS, 0);                          /* the pool below the lookout */
    ground(t, 2);
    t->hot->layout.exit_first = t->col;
    const int row = row_of(t);
    ground(t, length - t->col);
    t->level->goal_col = length - HOT_GOAL_FROM_END_COLS;
    t->level->goal_row = row;
    prop(t, HPROP_LANTERN, px(t->level->goal_col - 9) + 8.0f, top_of(row), 0);
}

/* The fan lies open on a flat rock at the far end of the terraces; lanterns mark the safe spots. */
static void lay_fan(Trail *t)
{
    const int first = t->col;
    flat(t, PLAIN, 12);
    fire_lantern_pickup_set(&t->level->lantern, (Vec2){ px(first + 7) + 8.0f, top_of(row_of(t)) });
    t->level->lantern.fan = true;
    prop(t, HPROP_LANTERN, px(first + 2) + 8.0f, top_of(row_of(t)), 0);
}

/* Toads sit in pairs of pools of their own (HOT_TOAD_POOL_COLS of water, a stone between): they hop from one to the other. The pools are down on the valley floor, where the water is at the lip, so
 * that no wall of rock stands beside a toad. Returns the middle of the pool laid. */
static float toad_pool(Trail *t)
{
    const float middle = px(t->col) + px(HOT_TOAD_POOL_COLS) / 2.0f;
    water(t, HOT_TOAD_POOL_COLS, 0);
    t->col += HOT_TOAD_POOL_COLS;
    return middle;
}

static void toad_pools(Trail *t)
{
    while (t->up > 0) {                                         /* down off the cliffs, a step at a time */
        t->up = t->up > 2 ? t->up - 2 : 0;
        ground(t, 3);
    }
    flat(t, PLAIN, 7);
    const float left = toad_pool(t);
    ground(t, 3);
    const float right = toad_pool(t);
    ground(t, 6);
    GeyserToadField *toads = &t->hot->toads;
    for (int i = 0; i < MAX_TOADS; i++) {
        if (!toads->items[i].active && geyser_toads_add(toads, (Vec2){ left, WATER_SURFACE_Y + 4.0f }, FACING_LEFT, rng_hash((uint32_t)t->col))) {
            toads->items[i].spot_x[1] = right;
            break;
        }
    }
}

/* Keeps the creatures out of a stretch that must be quiet. */
static void clear_between(Hotsprings *hot, float x0, float x1)
{
    for (int i = 0; i < MAX_MACAQUES; i++) {
        const float x = hot->macaques.items[i].body.pos.x;
        hot->macaques.items[i].active = hot->macaques.items[i].active && !(x >= x0 && x <= x1);
    }
    for (int i = 0; i < MAX_WISPS; i++) {
        const float x = hot->wisps.items[i].body.pos.x;
        hot->wisps.items[i].active = hot->wisps.items[i].active && !(x >= x0 && x <= x1);
    }
}

void level_build_hotsprings(Level *level, const LevelParams *params, uint32_t seed)
{
    Hotsprings *hot = &level->hotsprings;
    Trail t = { .level = level, .params = params, .map = &level->map, .hot = hot };
    rng_seed(&t.rng, rng_hash(seed ^ HOT_LAYOUT_STREAM));
    rng_seed(&t.dress, rng_hash(seed ^ HOT_DRESS_STREAM));
    hot->present = true;
    level->theme = params->theme;
    const int length = params->length_cols;
    const int terraces = (int)((float)length * HOT_TERRACES_FROM_SHARE);
    const int geysers = (int)((float)length * HOT_GEYSERS_FROM_SHARE);
    const int cave = (int)((float)length * HOT_CAVE_FROM_SHARE);
    const int cliffs_end = length - HOT_EXIT_COLS - 40;   /* (the cliffs' last stretch runs over its mark by a flat and a bridge; the lookout needs the rest) */

    t.up = HOT_TRAIL_ROWS;
    ground(&t, HOT_ENTRY_COLS);
    level->spawn = (Vec2){ ((float)SPAWN_COL + 0.5f) * (float)TILE_SIZE, top_of(row_of(&t)) };
    trail_part(&t, terraces);

    hot->layout.terraces_first = t.col;
    flat(&t, PLAIN, 14);                                        /* the old bathhouse, and the pipe's mouth */
    prop(&t, HPROP_BATHHOUSE, px(t.col - 10), top_of(row_of(&t)), 0);
    const Vec2 entry_pipe = pipe(&t, t.col - 5, row_of(&t));
    const Vec2 back_pipe = pipe(&t, t.col - 2, row_of(&t));
    prop(&t, HPROP_LANTERN, px(t.col) + 8.0f, top_of(row_of(&t)), 0);      /* lanterns mark the safe resting spots */
    ground(&t, 3);
    terraces_part(&t, (terraces + geysers) / 2);
    toad_pools(&t);
    terraces_part(&t, (terraces + 3 * geysers) / 4);
    toad_pools(&t);
    terraces_part(&t, geysers - 14);
    lay_fan(&t);

    hot->layout.geysers_first = t.col;
    geyser_part(&t, (geysers + cave) / 2);
    flat(&t, PLAIN, 9);                                         /* the lever that calms the vents ahead ("redirects the water") */
    (void)valves_add(&hot->levers, (Vec2){ px(t.col - 4) + 8.0f, top_of(row_of(&t)) - 10.0f }, HOT_VENT_GROUP, true);
    prop(&t, HPROP_LEVER, px(t.col - 4) + 8.0f, top_of(row_of(&t)), 0);
    prop(&t, HPROP_LANTERN, px(t.col - 7) + 8.0f, top_of(row_of(&t)), 0);
    const int calmed = t.col;
    geyser_part(&t, calmed + 30);
    for (int i = 0; i < MAX_STEAMS; i++) {
        Steam *vent = &hot->vents.items[i];
        vent->group = vent->active && vent->base.x > px(calmed) && vent->base.x < px(calmed + 40) ? HOT_VENT_GROUP : -1;
    }
    toad_pools(&t);
    geyser_part(&t, cave);
    cave_part(&t, entry_pipe, back_pipe);

    hot->layout.cliffs_first = t.col;
    flat(&t, PLAIN, 6);
    prop(&t, HPROP_LANTERN, px(t.col - 3) + 8.0f, top_of(row_of(&t)), 0);
    cliffs_part(&t, (t.col + cliffs_end) / 2);
    toad_pools(&t);
    cliffs_part(&t, cliffs_end);
    lookout_part(&t, length);

    /* The creatures, each from a stream of its own, on what was laid. */
    (void)steam_macaques_place(&hot->macaques, &level->map, seed, HOT_ENTRY_COLS + 8, hot->layout.exit_first - 6, params->flat_max_cols * 100 / 11);
    (void)kettle_wisps_place(&hot->wisps, &level->map, seed, HOT_ENTRY_COLS + 24, hot->layout.exit_first - 8, params->flat_max_cols * 100 / 11);
    clear_between(hot, level->lantern.base.x - 80.0f, level->lantern.base.x + 80.0f);
    clear_between(hot, px(hot->layout.cave_door_col - 7), px(hot->layout.room_last + 2));
    clear_between(hot, entry_pipe.x - 40.0f, back_pipe.x + 40.0f);
}
