/*
 * level_mine.c - What makes a level Abandoned Mine (see level_mine.h).
 */
#include "world/level_mine.h"

#include "world/mine_lamp.h"

#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "items/fire_lantern.h"
#include "world/level_builder.h"

/* How much of its plain weight each hazard keeps in each part of the mine, in percent: the tunnels are shafts, boulders and low beams; the rail run is jump gaps and beams to duck under
 * (the track is flat: no steps); the cavern, the shaft and the surface are laid, not rolled. */
static const int k_zone_percent[MINE_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                         pit  step block bar  field thin crevasse */
    [MINE_ZONE_TUNNELS]  =  { 80,  100, 100,  100, 0,    100, 0 },
    [MINE_ZONE_RAIL]     =  { 170, 0,   60,   150, 0,    0,   0 },
    [MINE_ZONE_GILDED]   =  { 0,   0,   0,    0,   0,    0,   0 },
    [MINE_ZONE_APPROACH] =  { 90,  110, 130,  100, 0,    70,  0 },
    [MINE_ZONE_SHAFT]    =  { 0,   0,   0,    0,   0,    0,   0 },
    [MINE_ZONE_EXIT]     =  { 0,   0,   0,    0,   0,    0,   0 },
};

MineZone mine_zone_at(int col, int length_cols, const MineLayout *layout)
{
    (void)length_cols;                                         /* (the zones are read from what has been laid, not from shares) */
    if (layout->exit_first > 0 && col >= layout->exit_first) {
        return MINE_ZONE_EXIT;
    }
    if (layout->shaft_first > 0 && col >= layout->shaft_first) {
        return MINE_ZONE_SHAFT;
    }
    if (layout->gilded_last > 0 && col > layout->gilded_last) {
        return MINE_ZONE_APPROACH;
    }
    if (layout->gilded_first > 0 && col >= layout->gilded_first) {
        return MINE_ZONE_GILDED;
    }
    if (layout->rail_first > 0 && col >= layout->rail_first && (layout->rail_last == 0 || col <= layout->rail_last)) {
        return MINE_ZONE_RAIL;
    }
    return MINE_ZONE_TUNNELS;
}

int mine_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[mine_zone_at(b->col, b->params->length_cols, &b->mine_layout)][kind] / 100;
}

/* ---- The parts laid in once -------------------------------------------------- */

bool mine_rail_due(const Builder *b, const MineLayout *layout, int limit)
{
    return layout->rail_first == 0 && (float)b->col / (float)b->params->length_cols >= MINE_RAIL_FROM_SHARE &&
           b->col + MINE_RAIL_BOARD_COLS + MINE_RAIL_COLS + MINE_RAIL_BAY_COLS + b->params->flat_min_cols <= limit;
}

void mine_emit_rail_start(Builder *b, MineLayout *layout)
{
    b->elevation = 0;
    layout->rail_first = b->col;
    emit_flat(b, MINE_RAIL_BOARD_COLS, false);
}

bool mine_bay_due(const Builder *b, const MineLayout *layout)
{
    return layout->rail_first > 0 && layout->rail_last == 0 && b->col >= layout->rail_first + MINE_RAIL_BOARD_COLS + MINE_RAIL_COLS;
}

void mine_emit_bay(Builder *b, MineLayout *layout)
{
    b->elevation = 0;
    layout->bay_first = b->col;
    layout->torch_col = b->col + MINE_RAIL_BAY_COLS / 2;
    emit_flat(b, MINE_RAIL_BAY_COLS, false);
    layout->rail_last = b->col - 1;
}

static int gilded_total_cols(void)
{
    return 2 * MINE_GILDED_ELEVATION * MINE_GILDED_STEP_COLS + MINE_GILDED_COLS;
}

bool mine_gilded_due(const Builder *b, const MineLayout *layout, int limit)
{
    return layout->rail_last > 0 && layout->gilded_first == 0 && b->col >= layout->rail_last + MINE_GILDED_AFTER_COLS &&
           b->col + gilded_total_cols() + b->params->flat_min_cols <= limit;
}

void mine_emit_gilded(Builder *b, MineLayout *layout)
{
    b->elevation = 0;
    layout->gilded_first = b->col;
    for (int e = 1; e <= MINE_GILDED_ELEVATION; e++) {         /* the ramp up: a row every MINE_GILDED_STEP_COLS columns, each a hop */
        b->elevation = e;
        emit_flat(b, MINE_GILDED_STEP_COLS, false);
    }
    layout->gallery_first = b->col + MINE_GALLERY_EDGE_COLS;
    emit_flat(b, MINE_GILDED_COLS, false);
    layout->gallery_last = b->col - 1 - MINE_GALLERY_EDGE_COLS;
    for (int e = MINE_GILDED_ELEVATION - 1; e >= 0; e--) {      /* ...and down again */
        b->elevation = e;
        emit_flat(b, MINE_GILDED_STEP_COLS, false);
    }
    layout->gilded_last = b->col - 1;
}

static int shaft_cols(void)
{
    return MINE_SHAFT_TIERS * (MINE_SHAFT_TIER_COLS + MINE_SHAFT_GAP_COLS) + MINE_SHAFT_GAP_COLS;
}

bool mine_shaft_due(const Builder *b, const MineLayout *layout, int limit)
{
    /* It comes last: when what is left of the level (to `limit`, where the generator stops) is the shaft and a lead of tunnel (the window is wider than any one hazard and its flat, so it is never stepped over). */
    const int need = MINE_SHAFT_BANK_COLS + shaft_cols();
    return layout->shaft_first == 0 && b->col + need + MINE_SHAFT_LEAD_COLS >= limit && b->col + need + b->params->flat_min_cols <= limit;
}

void mine_emit_shaft(Builder *b, MineLayout *layout)
{
    b->elevation = 0;
    emit_flat(b, MINE_SHAFT_BANK_COLS, false);                 /* the near bank, at the base (a drop from the tunnel's step, if it stood higher) */
    layout->shaft_first = b->col;
    b->col += shaft_cols();                                     /* the pit: the floor simply stops (the scaffolds are made in carve_mine) */
    layout->shaft_last = b->col - 1;
    b->elevation = BASE_SURFACE_ROW - MINE_SHAFT_TOP_ROW;       /* the surface bank */
    layout->exit_first = b->col;
}

/* ---- What is laid on the finished floor ------------------------------------------ */

/* The rock over the whole level, but for the hole where the lift cage goes up to the surface. */
static void put_roof(Level *level)
{
    TileMap *map = &level->map;
    const int hole = level->mine.layout.exit_first > 0 ? level->mine.layout.exit_first - 1 : map->cols;
    for (int col = 0; col < map->cols && col < hole; col++) {
        for (int row = 0; row < CAVE_ROOF_ROWS; row++) {
            tilemap_set(map, col, row, TILE_ROCK);
        }
    }
}

int mine_hatch_col(const MineLayout *layout, int side)
{
    if (layout->gallery_first == 0) {
        return 0;
    }
    return side == 0 ? layout->gallery_first + 4 : layout->gallery_last - 5;
}

/* The Flooded Gallery: the raised floor of the cavern is a slab, and under it lies a low half-drowned tunnel. A hatch two columns wide opens in the slab near each end (a drop into it, hidden
 * by the dark); a ladder at each end climbs back up through the slab and one tile over the floor. */
static void lay_gallery(Level *level)
{
    TileMap *map = &level->map;
    const MineLayout *lay = &level->mine.layout;
    if (lay->gallery_first == 0) {
        return;
    }
    const int top = BASE_SURFACE_ROW - MINE_GILDED_ELEVATION;                   /* the raised floor's surface row */
    const int slab_bottom = top + MINE_SLAB_ROWS;                                /* first row of the gallery's air */
    for (int col = lay->gallery_first; col <= lay->gallery_last; col++) {
        for (int row = slab_bottom; row < BASE_SURFACE_ROW; row++) {
            tilemap_set(map, col, row, TILE_EMPTY);
        }
    }
    for (int side = 0; side < 2; side++) {
        const int ladder = side == 0 ? lay->gallery_first : lay->gallery_last;       /* the climb out, at each end */
        for (int row = top - 1; row < BASE_SURFACE_ROW; row++) {
            tilemap_set(map, ladder, row, row == top ? TILE_SHELF : TILE_LADDER);      /* a one-way plank lies in the floor (he climbs through it and walks over it: the floor has no hole), and the ladder stands one tile above the floor (the user, 2026-12-18: "the ladders dont come all the way up"), as every ladder does, so he can step off onto it */
        }
        const int hatch = mine_hatch_col(lay, side);                                    /* the drop in */
        for (int dc = 0; dc < MINE_HATCH_COLS; dc++) {
            for (int row = top; row < slab_bottom; row++) {
                tilemap_set(map, hatch + dc, row, TILE_EMPTY);
            }
        }
    }
}

/* The Deep Shaft: tiers of one-way scaffold, each a row higher than the one before and MINE_SHAFT_GAP_COLS on, from the base floor up to the surface bank. */
static void lay_shaft(Level *level)
{
    TileMap *map = &level->map;
    const MineLayout *lay = &level->mine.layout;
    if (lay->shaft_first == 0) {
        return;
    }
    for (int tier = 0; tier < MINE_SHAFT_TIERS; tier++) {
        const int first = lay->shaft_first + MINE_SHAFT_GAP_COLS + tier * (MINE_SHAFT_TIER_COLS + MINE_SHAFT_GAP_COLS);
        for (int dc = 0; dc < MINE_SHAFT_TIER_COLS; dc++) {
            tilemap_set(map, first + dc, BASE_SURFACE_ROW - 1 - tier, TILE_SHELF);
        }
    }
}

/* The Miner's Torch, hanging in its bracket in the middle of the bay at the end of the rail run (put on the floor under it: he walks up and pulls it free). */
static void lay_torch(Level *level)
{
    const MineLayout *lay = &level->mine.layout;
    if (lay->torch_col == 0) {
        return;
    }
    level->lantern = (FireLanternPickup){ .active = true, .torch = true, .base = { ((float)lay->torch_col + 0.5f) * (float)TILE_SIZE, (float)(BASE_SURFACE_ROW * TILE_SIZE) } };
}

/* The row of the floor at `col`: its topmost solid tile under the roof. */
static int floor_at(const TileMap *map, int col)
{
    for (int row = CAVE_ROOF_ROWS; row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row)) {
            return row;
        }
    }
    return BASE_SURFACE_ROW;
}

/* Lamps: the scattered ones along the whole level, then the ones put by hand where it matters (the boarding flat, the torch's bay, both ends of the gallery, the shaft's foot and the surface). */
static void lay_lamps(Level *level, uint32_t seed)
{
    Mine *mine = &level->mine;
    const MineLayout *lay = &mine->layout;
    mine_lamps_clear(&mine->lamps);
    (void)mine_lamps_place(&mine->lamps, &level->map, seed, 8, lay->exit_first - 4);
    const int spots[] = { lay->rail_first - 3, lay->torch_col - 3, lay->gallery_first - 2, lay->gallery_last + 2, lay->shaft_first - 2, lay->exit_first + 4 };
    for (int i = 0; i < (int)(sizeof spots / sizeof spots[0]); i++) {
        const int col = spots[i];
        if (col > 0 && col < level->map.cols) {
            (void)mine_lamps_add(&mine->lamps, col, floor_at(&level->map, col), (float)i * 1.7f);
        }
    }
    mine->light_radius = MINE_LIGHT_RADIUS_PX;
}

/* The creatures: gremlins along the floors (at half the density on the rail run, where the cart meets them at speed), swoopers hung from the roof (not on the rail run), golems where there is room (tunnels and the cavern). */
static void lay_creatures(Level *level, uint32_t seed)
{
    Mine *mine = &level->mine;
    const MineLayout *lay = &mine->layout;
    const int first = SPAWN_COL + MINE_CREATURE_START_MARGIN_COLS;
    const int last = lay->exit_first - 4;
    gremlins_clear(&mine->gremlins);
    swoopers_clear(&mine->swoopers);
    golems_clear(&mine->golems);
    const struct { int from; int to; int percent; } k_gremlin[] = {
        { first, lay->rail_first - 6, 100 }, { lay->rail_first, lay->bay_first - 4, 200 }, { lay->bay_first + MINE_RAIL_BAY_COLS, last, 100 } };
    for (int i = 0; i < 3; i++) {
        (void)gremlins_place(&mine->gremlins, &level->map, seed, k_gremlin[i].from, k_gremlin[i].to, k_gremlin[i].percent, first, last);
    }
    (void)swoopers_place(&mine->swoopers, &level->map, seed, first, lay->rail_first - 6, 100, first, last);
    (void)swoopers_place(&mine->swoopers, &level->map, seed, lay->bay_first + MINE_RAIL_BAY_COLS, last, 100, first, last);
    (void)golems_place(&mine->golems, &level->map, seed, first + 20, lay->rail_first - 8, 100, first, last);
    (void)golems_place(&mine->golems, &level->map, seed, lay->gilded_first, lay->gilded_last, 100, first, last);
    (void)golems_place(&mine->golems, &level->map, seed, lay->shaft_last + 6, last, 100, first, last);
}

/* Falling rock: stalactites along the whole roof but the surface, cave-in zones in the tunnels and the cavern, boulders let go at the top of the cavern's ramp. */
static void lay_rockfall(Level *level, uint32_t seed)
{
    Mine *mine = &level->mine;
    const MineLayout *lay = &mine->layout;
    RockfallField *field = &mine->rockfall;
    rockfall_clear(field, seed);
    const int first = SPAWN_COL + MINE_CREATURE_START_MARGIN_COLS;
    (void)rockfall_place_stalactites(field, &level->map, seed, first, lay->exit_first - 4);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xCA7E1A5Eu));
    const int stretches[][2] = { { first + 12, lay->rail_first - 10 }, { lay->gilded_first + 20, lay->gilded_last - 8 }, { lay->bay_first + MINE_RAIL_BAY_COLS + 4, lay->shaft_first - 14 } };
    for (int s = 0; s < 3; s++) {
        int col = stretches[s][0];
        while (col + CAVEIN_ZONE_MAX_COLS < stretches[s][1]) {
            const int width = rng_range(&rng, CAVEIN_ZONE_MIN_COLS, CAVEIN_ZONE_MAX_COLS);
            if (rng_percent(&rng, 100 / CAVEIN_PERCENT_OF_TUNNELS * 2)) {
                (void)rockfall_add_zone(field, col, col + width - 1);
            }
            col += width + rng_range(&rng, 24, 44);
        }
    }
    if (lay->gilded_first > 0) {                                           /* the ramp up to the cavern: boulders roll down it towards him */
        const int top_row = BASE_SURFACE_ROW - MINE_GILDED_ELEVATION;
        rockfall_set_ramp(field, ((float)(lay->gilded_first + 2) + 0.5f) * (float)TILE_SIZE, (float)(top_row * TILE_SIZE));
    }
}

/* The five trapped miners: on the floor of the Flooded Gallery under the cavern, behind rubble, in the middle of five equal parts of the stretch between the drops in (a drop never lands on one). */
static void lay_miners(Level *level)
{
    const MineLayout *lay = &level->mine.layout;
    if (lay->gallery_first == 0) {
        return;
    }
    const int first = lay->gallery_first + MINE_MINER_EDGE_COLS;
    const int last = lay->gallery_last - MINE_MINER_EDGE_COLS;
    for (int i = 0; i < VILLAGER_COUNT; i++) {
        const int col = first + (2 * i + 1) * (last - first) / (2 * VILLAGER_COUNT);
        (void)villagers_add(&level->villagers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(BASE_SURFACE_ROW * TILE_SIZE) }, i);
    }
}

/* Rusted spike beds on the flat floor of the tunnels and the approach (never on the rail run, the cavern, the shaft or the surface). The floor never slides here (the user, 2026-12-18: no slippery drip puddles). */
static void lay_floor_hazards(Level *level, uint32_t seed)
{
    const MineLayout *lay = &level->mine.layout;
    TileMap *map = &level->map;
    const int first = SPAWN_COL + MINE_SPIKE_START_COLS;
    const int end = lay->exit_first > 0 ? lay->exit_first : map->cols;
    (void)spikes_place(&level->spikes, map, seed, first, end - MINE_SPIKE_END_COLS, NULL);
    for (int s = 0; s < MAX_SPIKES; s++) {
        Spike *spike = &level->spikes.items[s];
        const int col = (int)(spike->feet.x / (float)TILE_SIZE);
        const bool rail = lay->rail_first > 0 && col >= lay->rail_first - 2 && col <= lay->bay_first + MINE_RAIL_BAY_COLS;
        const bool gilded = lay->gilded_first > 0 && col >= lay->gilded_first - 2 && col <= lay->gilded_last + 2;
        const bool shaft = lay->shaft_first > 0 && col >= lay->shaft_first - 2;
        spike->active = spike->active && !rail && !gilded && !shaft;
    }
}

void carve_mine(Level *level, const LevelParams *p, uint32_t seed)
{
    (void)p;
    Mine *mine = &level->mine;
    mine->present = true;
    put_roof(level);
    lay_gallery(level);
    lay_shaft(level);
    lay_torch(level);
    lay_lamps(level, seed);
    lay_creatures(level, seed);
    lay_rockfall(level, seed);
    lay_miners(level);
    lay_floor_hazards(level, seed);
}
