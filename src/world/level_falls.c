/*
 * level_falls.c - What makes a level Arctic Falls (see level_falls.h).
 */
#include "world/level_falls.h"

#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "world/level_builder.h"
#include "world/mover.h"

/* How much of its plain weight each hazard keeps in each part, in percent: the shelf is open glazed ice with cracked plates, the camp a snowy flat of huts (blocks) and racks (bars), the climb's own stretch is quiet,
 * the rapids are water gaps and cracking plates at the head of the falls. */
static const int k_zone_percent[FALLS_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                         pit  step block bar  field thin crevasse */
    [FALLS_ZONE_SHELF]  = { 50,  0,   70,   40,  0,    110, 0 },
    [FALLS_ZONE_CAMP]   = { 0,   0,   130,  120, 0,    30,  0 },
    [FALLS_ZONE_CLIMB]  = { 0,   0,   60,   60,  0,    0,   0 },
    [FALLS_ZONE_RAPIDS] = { 25,  0,   40,   30,  0,    70,  160 },
    [FALLS_ZONE_EXIT]   = { 0,   0,   0,    0,   0,    0,   0 },
};

FallsZone falls_zone_at(int col, int length_cols)
{
    if (col >= length_cols - FALLS_EXIT_COLS) {
        return FALLS_ZONE_EXIT;
    }
    const float share = (float)col / (float)length_cols;
    if (share < FALLS_CAMP_FROM_SHARE) {
        return FALLS_ZONE_SHELF;
    }
    if (share < FALLS_CLIMB_FROM_SHARE) {
        return FALLS_ZONE_CAMP;
    }
    return share < FALLS_RAPIDS_FROM_SHARE ? FALLS_ZONE_CLIMB : FALLS_ZONE_RAPIDS;
}

int falls_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[falls_zone_at(b->col, b->params->length_cols)][kind] / 100;
}

/* ---- The climb, laid in once ------------------------------------------------------ */

/* The columns of the climb, from the first ledge to the drop: two walls with a ledge between, the top, and a landing after. */
#define CLIMB_COLS (2 * FALLS_LEDGE_COLS + FALLS_STEP_LEDGE_COLS * 2 + 6)

bool falls_climb_due(const Builder *b, const FallsLayout *layout, int limit)
{
    return layout->climb_first == 0 && (float)b->col / (float)b->params->length_cols >= FALLS_CLIMB_FROM_SHARE &&
           b->col + CLIMB_COLS + b->params->flat_min_cols <= limit;
}

/* A small ice ledge hung against the foot of the wall that rises at the builder's column: planks he can jump up through and stand on, a jump over the floor, so the wall is two jumps and not one. */
static void hang_ledge(Builder *b)
{
    const int row = surface_row(b) - FALLS_STEP_LEDGE_ROWS;
    for (int dc = 0; dc < FALLS_STEP_LEDGE_COLS; dc++) {
        tilemap_set(b->map, b->col - 2 - FALLS_STEP_LEDGE_COLS + dc, row, TILE_SHELF);
    }
}

void falls_emit_climb(Builder *b, FallsLayout *layout)
{
    layout->climb_first = b->col;
    layout->wall_col[0] = b->col;
    hang_ledge(b);
    b->elevation += FALLS_TIER_A_ROWS;
    emit_flat(b, FALLS_LEDGE_COLS, false);
    layout->wall_col[1] = b->col;
    hang_ledge(b);
    b->elevation += FALLS_TIER_B_ROWS;
    emit_flat(b, FALLS_LEDGE_COLS, false);
    layout->top_first = layout->wall_col[1];
    b->elevation -= FALLS_DROP_ROWS;                                    /* down off the top of the falls, to the rapids' level */
    layout->rapids_first = b->col;
}

void falls_emit_exit(Builder *b, FallsLayout *layout)
{
    layout->exit_first = b->col;
}

/* ---- Gaps: slabs, plates ------------------------------------------------------------ */

void falls_emit_gap(Builder *b, int cols)
{
    FallsLayout *layout = &b->falls_layout;
    if (layout->gap_count < MAX_FALLS_GAPS) {
        layout->gaps[layout->gap_count++] = (FallsGap){ b->col, cols, surface_row(b) };
    }
    const int kind = rng_range(&b->rng, 0, 99);
    const TileType tile = kind < 40 ? TILE_ICE : (kind < 75 ? TILE_THIN_ICE : TILE_SHELF);       /* slabs, plates that fall 0.6 s after the first step, snow bridges */
    emit_slabs(b, cols, tile, FALLS_PLATE_COLS, FALLS_PLATE_GAP_MIN_COLS, FALLS_PLATE_GAP_MAX_COLS, 0);
}

/* ---- What is laid on the finished floor ---------------------------------------------- */

/* The ice: the shelf's and the rapids' floors glaze over (slick), the camp stays snow; the climb is a mass of frozen waterfall (every tile of it ice) under a floor of snow, so its walls are the ice a harpoon sticks in. */
static void freeze_ground(Level *level)
{
    TileMap *map = &level->map;
    const FallsLayout *lay = &level->falls.layout;
    for (int col = 0; col < map->cols; col++) {
        const bool camp = lay->camp_first > 0 && col >= lay->camp_first && col < lay->climb_first;
        const bool climb = col >= lay->climb_first && col < lay->rapids_first;
        bool top = true;
        for (int row = 0; row < map->rows; row++) {
            if (!tilemap_is_solid(map, col, row) || tilemap_get(map, col, row) != TILE_GROUND) {
                continue;
            }
            const bool snow_top = top && (camp || climb);                       /* the camp and the climb's ledges are snow on top... */
            top = false;
            if (!snow_top && !camp) {
                tilemap_set(map, col, row, TILE_ICE);                           /* ...everything else, and all that is under any floor but the camp's, is ice (the walls a harpoon sticks in) */
            }
        }
    }
}

/* The Falls Cave: a corridor in the mass behind the first wall, closed by a cracked wall two rows tall in the wall's face; five baby seals in ice pockets in it. */
static void carve_cave(Level *level)
{
    FallsLayout *lay = &level->falls.layout;
    TileMap *map = &level->map;
    const int floor_row = BASE_SURFACE_ROW;
    lay->cave_door_col = lay->wall_col[0];
    lay->cave_first = lay->cave_door_col + 1;
    lay->cave_last = lay->cave_door_col + FALLS_CAVE_COLS;
    for (int row = floor_row - FALLS_CAVE_ROWS; row < floor_row; row++) {
        tilemap_set(map, lay->cave_door_col, row, TILE_FROST_WALL);
        for (int col = lay->cave_first; col <= lay->cave_last; col++) {
            tilemap_set(map, col, row, TILE_EMPTY);
        }
    }
    for (int col = lay->cave_first; col <= lay->cave_last; col++) {
        tilemap_set(map, col, floor_row, TILE_GROUND);                  /* dry floor: no sliding in the cave */
    }
}

/* A drifting floe over some of the wide gaps (it carries him across; the slabs are the way that never fails). It floats a row under the slabs, inside the gap's own columns, so it never overlaps any tile (the
 * user's rule, 2026-12-20: a moving platform never overlaps the floor), and a floe is a tile lower than the banks: a step down on, a hop up off. */
static void lay_floes(Level *level, uint32_t seed)
{
    const FallsLayout *lay = &level->falls.layout;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xF10E5EEDu));
    for (int i = 0; i < lay->gap_count; i++) {
        const FallsGap *gap = &lay->gaps[i];
        if (gap->cols >= FALLS_GAP_MIN_COLS && rng_percent(&rng, FALLS_FLOE_PERCENT)) {
            const float top = (float)((gap->surface_row + FALLS_FLOE_SINK_ROWS) * TILE_SIZE);
            const float from = (float)(gap->first_col * TILE_SIZE);
            const float to = (float)((gap->first_col + gap->cols) * TILE_SIZE - MOVER_CATWALK_COLS * TILE_SIZE);
            (void)movers_add(&level->workshop.movers, MOVER_CATWALK, (Vec2){ from, top }, (Vec2){ to, top }, (float)(MOVER_CATWALK_COLS * TILE_SIZE), rng_float(&rng, 0.0f, MOVER_CATWALK_PERIOD));
        }
    }
}

/* The Narwhal Harpoon, lashed to a sled at the far end of the camp: the nearest flat floor before the first wall of the falls. */
static void lay_sled(Level *level)
{
    const FallsLayout *lay = &level->falls.layout;
    for (int col = lay->climb_first - FALLS_HARPOON_FROM_CLIMB_COLS; col > lay->camp_first + 4; col--) {
        int row;
        if (bone_walk_spot(&level->map, col, 5, &row)) {
            fire_lantern_pickup_set(&level->lantern, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) });
            level->lantern.harpoon = true;
            return;
        }
    }
}

/* Takes the creatures out of what must stay clear: the harpoon's sled (it must be seen and taken in peace) and the Falls Cave (a corridor two rows high). */
static void clear_creatures_between(Falls *falls, float x0, float x1)
{
    for (int i = 0; i < MAX_TROOPERS; i++) {
        const float x = falls->troopers.items[i].body.pos.x;
        falls->troopers.items[i].active = falls->troopers.items[i].active && !(x >= x0 && x <= x1);
    }
    for (int i = 0; i < MAX_WALRUSES; i++) {
        const float x = falls->walruses.items[i].body.pos.x;
        falls->walruses.items[i].active = falls->walruses.items[i].active && !(x >= x0 && x <= x1);
    }
}

/* Overhangs of frozen rock, FALLS_OVERHANG_COLS wide, FALLS_OVERHANG_AIR_ROWS over flat floor (a jump never touches one): the icicles of the falling ice hang under them. */
static void lay_overhangs(Level *level, uint32_t seed, int first, int last)
{
    TileMap *map = &level->map;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x1CE0C4A7u));
    int col = first + rng_range(&rng, 0, FALLS_OVERHANG_GAP_MIN_COLS);
    while (col + FALLS_OVERHANG_COLS < last) {
        int row;
        bool flat = bone_walk_spot(map, col, FALLS_OVERHANG_AIR_ROWS, &row);
        for (int dc = 1; flat && dc < FALLS_OVERHANG_COLS; dc++) {
            int other;
            flat = bone_walk_spot(map, col + dc, FALLS_OVERHANG_AIR_ROWS, &other) && other == row;
        }
        if (!flat) {
            col++;
            continue;
        }
        for (int dc = 0; dc < FALLS_OVERHANG_COLS; dc++) {
            tilemap_set(map, col + dc, row - FALLS_OVERHANG_AIR_ROWS, TILE_BRICK);
        }
        col += FALLS_OVERHANG_COLS + rng_range(&rng, FALLS_OVERHANG_GAP_MIN_COLS, FALLS_OVERHANG_GAP_MAX_COLS);
    }
}

/* The creatures and hazards of the stage, each from a stream of its own: troopers and walruses on the floor, piranhas in the water gaps, geysers over the rapids, ice chunks under every overhang, a curtain at the lip of the falls. */
static void lay_dangers(Level *level, const LevelParams *p, uint32_t seed)
{
    Falls *falls = &level->falls;
    const FallsLayout *lay = &falls->layout;
    const int first = FALLS_START_MARGIN_COLS;
    const int last = lay->exit_first - 6;
    (void)troopers_place(&falls->troopers, &level->map, seed, first, last, 100);
    (void)walruses_place(&falls->walruses, &level->map, seed, first + 20, last, 100);
    (void)piranhas_place(&falls->piranhas, lay->gaps, lay->gap_count, WATER_SURFACE_Y, seed);
    if (lay->rapids_first > 0) {
        (void)geysers_place(&falls->geysers, &level->map, seed, lay->rapids_first + GEYSER_FIRST_COL_MARGIN, lay->exit_first - GEYSER_FIRST_COL_MARGIN);
    }
    lay_overhangs(level, seed, first, last);
    (void)icicles_place(&falls->icicles, &level->map, seed, first, last);
    if (lay->cave_first > 0) {
        clear_creatures_between(falls, (float)((lay->cave_first - 2) * TILE_SIZE), (float)((lay->cave_last + 2) * TILE_SIZE));
    }
    if (level->lantern.harpoon) {
        const float x = level->lantern.base.x;
        clear_creatures_between(falls, x - (float)(HARPOON_PICKUP_CLEAR_COLS * TILE_SIZE), x + (float)(HARPOON_PICKUP_CLEAR_COLS * TILE_SIZE));
    }
    (void)p;
}

void carve_falls(Level *level, const LevelParams *p, uint32_t seed)
{
    Falls *falls = &level->falls;
    FallsLayout *layout = &falls->layout;
    falls->present = true;
    layout->camp_first = (int)((float)p->length_cols * FALLS_CAMP_FROM_SHARE);
    freeze_ground(level);
    if (layout->climb_first > 0) {
        carve_cave(level);
        for (int i = 0; i < 5; i++) {                                   /* the seals: in pockets of ice, two columns apart */
            const int col = layout->cave_first + 1 + 2 * i;
            (void)villagers_add(&level->villagers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(BASE_SURFACE_ROW * TILE_SIZE) }, i);
        }
    }
    lay_floes(level, seed);
    lay_sled(level);
    if (layout->climb_first > 0) {                                      /* the camp: its huts and racks stand on its floor, away from the harpoon's sled */
        const int sled_col = level->lantern.harpoon ? (int)(level->lantern.base.x / (float)TILE_SIZE) : -1000;
        (void)falls_props_place(&falls->props, &level->map, seed, layout->camp_first, layout->climb_first - FALLS_PROP_END_MARGIN_COLS, sled_col, HARPOON_PICKUP_CLEAR_COLS);
    }
    lay_dangers(level, p, seed);
}
