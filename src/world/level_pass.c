/*
 * level_pass.c - What makes a level Blizzard Pass (see level_pass.h).
 */
#include "world/level_pass.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "world/level_builder.h"

/* How much of its plain weight each hazard keeps in each part of the pass, in percent: the snowfield is open with rocks to shelter behind, the ravine is steps and crevasses,
 * the slope's shoulders and the summit have crevasses between the ridges; the graveyard and the last run are laid flat. */
static const int k_zone_percent[PASS_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                          pit  step block bar  field thin crevasse */
    [PASS_ZONE_APPROACH]  = { 0,   40,  110,  40,  0,    0,   0 },
    [PASS_ZONE_RAVINE]    = { 60,  120, 150,  120, 0,    0,   80 },
    [PASS_ZONE_SLOPE]     = { 50,  60,  170,  80,  0,    0,   50 },
    [PASS_ZONE_GRAVEYARD] = { 0,   0,   0,    0,   0,    0,   0 },
    [PASS_ZONE_SUMMIT]    = { 80,  140, 150,  100, 0,    0,   130 },
    [PASS_ZONE_EXIT]      = { 0,   0,   0,    0,   0,    0,   0 },
};

PassZone pass_zone_at(int col, int length_cols, const PassLayout *layout)
{
    if (col >= length_cols - PASS_EXIT_COLS) {
        return PASS_ZONE_EXIT;
    }
    if (layout->graveyard_first > 0) {
        if (col >= layout->graveyard_first && col <= layout->graveyard_last) {
            return PASS_ZONE_GRAVEYARD;
        }
        if (col > layout->graveyard_last) {
            return PASS_ZONE_SUMMIT;
        }
    }
    if (layout->slope_first > 0 && col >= layout->slope_first) {
        return col <= layout->slope_last ? PASS_ZONE_SLOPE : (layout->graveyard_first > 0 ? PASS_ZONE_SUMMIT : PASS_ZONE_SLOPE);
    }
    const float share = (float)col / (float)length_cols;
    if (share < PASS_RAVINE_FROM_SHARE) {
        return PASS_ZONE_APPROACH;
    }
    return share < PASS_SLOPE_FROM_SHARE ? PASS_ZONE_RAVINE : PASS_ZONE_SLOPE;
}

int pass_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[pass_zone_at(b->col, b->params->length_cols, &b->pass_layout)][kind] / 100;
}

/* ---- The parts laid in once -------------------------------------------------- */

bool pass_slope_due(const Builder *b, const PassLayout *layout, int limit)
{
    return layout->slope_first == 0 && (float)b->col / (float)b->params->length_cols >= PASS_SLOPE_FROM_SHARE &&
           b->col + PASS_SLOPE_COLS + b->params->flat_min_cols <= limit;
}

/* One step of the slope: the floor changes by `delta` rows and runs flat for PASS_SLOPE_STEP_COLS. */
static void slope_step(Builder *b, int delta)
{
    b->elevation += delta;
    emit_flat(b, PASS_SLOPE_STEP_COLS, false);
}

void pass_emit_slope(Builder *b, PassLayout *layout)
{
    layout->slope_first = b->col;
    while (b->elevation < MAX_ELEVATION_ROWS) {                 /* the shoulder: up to the top of the pass... */
        slope_step(b, 1);
    }
    for (int i = 0; i < MAX_ELEVATION_ROWS; i++) {              /* ...down the steps... */
        slope_step(b, -1);
    }
    emit_flat(b, PASS_SLOPE_VALLEY_COLS, false);                /* ...along the valley... */
    for (int i = 0; i < MAX_ELEVATION_ROWS; i++) {              /* ...and up again */
        slope_step(b, 1);
    }
    layout->slope_last = b->col - 1;
}

bool pass_graveyard_due(const Builder *b, const PassLayout *layout, int limit)
{
    return layout->slope_first > 0 && layout->graveyard_first == 0 && b->col > layout->slope_last &&
           (float)b->col / (float)b->params->length_cols >= PASS_GRAVEYARD_FROM_SHARE &&
           b->col + PASS_GRAVEYARD_COLS + b->params->flat_min_cols <= limit;
}

void pass_emit_graveyard(Builder *b, PassLayout *layout)
{
    b->elevation = 0;
    layout->graveyard_first = b->col;
    layout->graveyard_last = b->col + PASS_GRAVEYARD_COLS - 1;
    emit_flat(b, PASS_GRAVEYARD_COLS, false);
}

void pass_emit_exit(Builder *b, PassLayout *layout)
{
    layout->exit_first = b->col;
    while (b->elevation < MAX_ELEVATION_ROWS) {                 /* a stair up to the crest: the pole stands on the summit */
        b->elevation++;
        emit_flat(b, 3, false);
    }
}

/* ---- Crevasses --------------------------------------------------------------- */

/*
 * Slabs `width` wide of `tile` across a gap of `cols` columns, at the floor's level: each after a gap of `gap_min`..`gap_max` columns (the first from the near bank), until
 * what is left to the far bank is a jump he can make; never a single column left at the end (the lava fields' rule).
 */
static void lay_slabs(Builder *b, int cols, TileType tile, int width, int gap_min, int gap_max)
{
    const int row = surface_row(b);
    const int widest = mini(gap_max, level_limit_pit_cols() - PASS_WIND_JUMP_LOSS_COLS);
    int pos = 0;
    while (cols - pos > widest) {
        const int room = cols - pos - width;
        const int most = mini(widest, room);
        int gap = rng_range(&b->rng, mini(gap_min, most), most);
        if (room - gap == 1) {
            gap += gap < most ? 1 : -1;
        }
        for (int i = 0; i < width; i++) {
            tilemap_set(b->map, b->col + pos + gap + i, row, tile);
        }
        pos += gap + width;
    }
}

void pass_emit_crevasse(Builder *b, int cols)
{
    PassLayout *layout = &b->pass_layout;
    if (layout->crevasse_count < MAX_PASS_CREVASSES) {
        layout->crevasse_first[layout->crevasse_count] = b->col;
        layout->crevasse_cols[layout->crevasse_count] = cols;
        layout->crevasse_count++;
    }
    const int kind = rng_range(&b->rng, 0, 99);
    if (kind < 40) {                                            /* a rope bridge: planks you can walk over (and jump up through) */
        for (int i = 0; i < cols; i++) {
            tilemap_set(b->map, b->col + i, surface_row(b), TILE_SHELF);
        }
    } else if (kind < 75) {                                     /* ice floes */
        lay_slabs(b, cols, TILE_ICE, PASS_FLOE_COLS, PASS_FLOE_GAP_MIN_COLS, PASS_FLOE_GAP_MAX_COLS);
    } else {                                                    /* crumbling ledges: they go CRUMBLE_SECONDS after the first step */
        lay_slabs(b, cols, TILE_THIN_ICE, PASS_LEDGE_COLS, PASS_LEDGE_GAP_COLS, PASS_LEDGE_GAP_COLS + 1);
    }
}

/* ---- What is laid on the finished floor ------------------------------------------ */

typedef struct Scatter {
    PassPropKind kind;
    int gap_min;
    int gap_max;
} Scatter;

/* The scenery along the whole pass: the ground detail, and what marks the way (rocks, lantern posts), by how often each turns up. */
static const Scatter k_scatter[] = {
    { PROP_SKULL, 12, 26 }, { PROP_RIBCAGE, 22, 40 }, { PROP_FEMURS, 16, 32 }, { PROP_SPINE, 28, 50 }, { PROP_SWORD, 30, 56 }, { PROP_SHIELD, 34, 60 },
    { PROP_FOOTPRINTS, 9, 20 }, { PROP_DRAG, 34, 60 }, { PROP_BONE_PILE, 26, 46 }, { PROP_WRECK, 46, 80 }, { PROP_DEAD_TREE, 30, 50 },
    { PROP_BANNER, 40, 70 }, { PROP_SHELTER_ROCK, 20, 34 }, { PROP_LANTERN_POST, 24, 38 },
};

static void lay_props(Level *level, uint32_t seed)
{
    Pass *pass = &level->pass;
    const PassLayout *lay = &pass->layout;
    const int first = SPAWN_COL + PASS_PROP_FIRST_COLS;
    const int last = lay->exit_first - 2;
    for (int i = 0; i < (int)(sizeof k_scatter / sizeof k_scatter[0]); i++) {
        (void)pass_props_scatter(&pass->props, &level->map, seed, k_scatter[i].kind, first, last, k_scatter[i].gap_min, k_scatter[i].gap_max, &pass->wind);
    }
    if (lay->graveyard_first > 0) {                             /* the graveyard: headstones leaning in the snow, wooden markers, a lantern at each end, bones about */
        const int from = lay->graveyard_first + 1;
        const int to = lay->graveyard_last - 1;
        (void)pass_props_scatter(&pass->props, &level->map, seed, PROP_HEADSTONE, from, to, 3, 6, &pass->wind);
        (void)pass_props_scatter(&pass->props, &level->map, seed, PROP_GRAVE_MARKER, from, to, 4, 8, NULL);
        (void)pass_props_scatter(&pass->props, &level->map, seed ^ 0x77u, PROP_SKULL, from, to, 7, 14, NULL);
        (void)pass_props_scatter(&pass->props, &level->map, seed ^ 0x78u, PROP_BONE_PILE, from, to, 9, 16, NULL);
    }
}

/* A rocky ledge for an archer a way over the path, with an ice wall up to it: PASS_LEDGE_MIN_COLS..MAX wide, placed along the pass on flat floor. */
static void lay_ledges(Level *level, uint32_t seed)
{
    TileMap *map = &level->map;
    Wind *wind = &level->pass.wind;
    const PassLayout *lay = &level->pass.layout;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x1ED6E5u));
    int col = lay->ravine_first + 4;
    int made = 0;
    while (col < lay->exit_first - 20 && made < MAX_PASS_LEDGES) {
        const int cols = rng_range(&rng, PASS_LEDGE_MIN_COLS, PASS_LEDGE_MAX_COLS);
        if (lay->graveyard_first > 0 && col + cols + 3 >= lay->graveyard_first && col <= lay->graveyard_last + 3) {
            col = lay->graveyard_last + 4;                      /* none over the graveyard: its own route runs there */
            continue;
        }
        bool brick;
        const int surface = bone_top_row(map, col, &brick);
        bool good = surface >= PASS_LEDGE_ROWS_UP + 5 && !brick;
        for (int dc = -1; dc <= cols + 1 && good; dc++) {
            good = bone_top_row(map, col + dc, &brick) == surface && !brick;
            for (int up = 1; up <= PASS_LEDGE_ROWS_UP + 4 && good; up++) {
                good = tilemap_get(map, col + dc, surface - up) == TILE_EMPTY;
            }
        }
        if (!good) {
            col++;
            continue;
        }
        const bool mirrored = rng_percent(&rng, 50);
        const int top = surface - PASS_LEDGE_ROWS_UP;
        const int stones = mirrored ? col : col + 1;
        const int ladder = mirrored ? col + cols : col;
        for (int c = stones; c < stones + cols; c++) {
            tilemap_set(map, c, top, TILE_BRICK);
        }
        for (int r = top - 1; r < surface; r++) {
            tilemap_set(map, ladder, r, TILE_LADDER);
        }
        const float x = ((float)ladder + 0.5f) * (float)TILE_SIZE;
        (void)wind_add_shelter(wind, x - (float)(WIND_SHELTER_LEE_COLS * TILE_SIZE), x + (float)TILE_SIZE / 2.0f);     /* an ice wall breaks the wind too */
        made++;
        col += cols + rng_range(&rng, PASS_LEDGE_GAP_MIN_COLS, PASS_LEDGE_GAP_MAX_COLS);
    }
}

/* The gorge shelters every crevasse from the gusts (only the steady wind blows there), with the run-up before it and the landing after: a jump over it is never against a peak. */
static void lay_lulls(Level *level)
{
    const PassLayout *lay = &level->pass.layout;
    for (int i = 0; i < lay->crevasse_count; i++) {
        const float from = (float)((lay->crevasse_first[i] - PASS_LULL_RUNUP_COLS) * TILE_SIZE);
        const float to = (float)((lay->crevasse_first[i] + lay->crevasse_cols[i] + PASS_LULL_LANDING_COLS) * TILE_SIZE);
        (void)wind_add_lull(&level->pass.wind, from, to);
    }
}

/* Dead trees with one-way branches: a run of snow-covered branch BRANCH_COLS wide, PASS_BRANCH_ROWS_UP over flat floor, with the tree at its foot. */
static void lay_branches(Level *level, uint32_t seed)
{
    TileMap *map = &level->map;
    const PassLayout *lay = &level->pass.layout;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xB2A9C4E5u));
    int col = SPAWN_COL + 14;
    while (col < lay->exit_first - 12) {
        bool brick;
        const int surface = bone_top_row(map, col, &brick);
        bool good = surface >= PASS_BRANCH_ROWS_UP + 3 && !brick;
        for (int dc = -2; dc <= PASS_BRANCH_COLS + 1 && good; dc++) {
            good = bone_top_row(map, col + dc, &brick) == surface && !brick;
            for (int up = 1; up <= PASS_BRANCH_ROWS_UP + 2 && good; up++) {
                good = tilemap_get(map, col + dc, surface - up) == TILE_EMPTY;
            }
        }
        if (!good) {
            col++;
            continue;
        }
        for (int c = col + 1; c <= col + PASS_BRANCH_COLS; c++) {
            tilemap_set(map, c, surface - PASS_BRANCH_ROWS_UP, TILE_SHELF);
        }
        (void)pass_props_add(&level->pass.props, PROP_DEAD_TREE, ((float)col + 0.5f) * (float)TILE_SIZE, (float)(surface * TILE_SIZE), 3);     /* variant 3: the one with the branch */
        col += PASS_BRANCH_COLS + rng_range(&rng, PASS_BRANCH_GAP_MIN_COLS, PASS_BRANCH_GAP_MAX_COLS);
    }
}

/* The Winter Staff, planted upright at the end of the approach on the nearest flat snow before it. */
static void lay_staff(Level *level)
{
    PassLayout *lay = &level->pass.layout;
    for (int col = lay->ravine_first - PASS_STAFF_FROM_END_COLS; col > SPAWN_COL + 8; col--) {
        int row;
        if (bone_walk_spot(&level->map, col, 4, &row)) {
            lay->staff_col = col;
            level->lantern = (FireLanternPickup){ .active = true, .bell = true, .base = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) } };
            return;
        }
    }
}

/* Wrecked sleds on the slope and the ridge: a hump of two columns, one row high, a little before a rock that is two or three rows high, so that a snowball rolling off it flies over. */
static void lay_sleds(Level *level)
{
    TileMap *map = &level->map;
    AvalancheField *field = &level->pass.avalanche;
    const PassLayout *lay = &level->pass.layout;
    const int from[2] = { lay->slope_first, lay->summit_first };
    const int to[2] = { lay->slope_last, lay->exit_first - 8 };
    for (int zone = 0; zone < 2 && from[zone] > 0; zone++) {
        for (int col = from[zone] + 4; col < to[zone]; col++) {
            bool brick;
            const int here = bone_top_row(map, col, &brick);
            const int wall = bone_top_row(map, col - 1, &brick);
            if (here < 0 || wall < 0 || here - wall < 2 || here - wall > 3) {
                continue;                                       /* not the foot of a wall two or three rows high on its left */
            }
            const int sled = col + 3;                           /* the hump three columns out from it */
            bool clear = true;
            for (int dc = 0; dc < PASS_SLED_COLS + 2 && clear; dc++) {
                clear = bone_top_row(map, sled + dc - 1, &brick) == here && tilemap_get(map, sled + dc - 1, here - 1) == TILE_EMPTY;
            }
            if (clear && avalanche_add_sled(field, sled, PASS_SLED_COLS)) {
                for (int dc = 0; dc < PASS_SLED_COLS; dc++) {
                    tilemap_set(map, sled + dc, here - 1, TILE_ROCK);                 /* (rock: the painter of the pass leaves these tiles to the sled) */
                }
                col = sled + PASS_SLED_COLS + 10;
            }
        }
    }
}

/* The hidden Frozen Graveyard's route: a shelf PASS_GRAVEYARD_ROUTE_ROWS over the flat, an ice wall up at each end, gift boxes on it and five frozen travelers. */
static void lay_graveyard(Level *level)
{
    TileMap *map = &level->map;
    const PassLayout *lay = &level->pass.layout;
    if (lay->graveyard_first == 0) {
        return;
    }
    const int floor = BASE_SURFACE_ROW;                         /* (the graveyard is laid at the base height) */
    const int first = lay->graveyard_first + PASS_GRAVEYARD_EDGE_COLS;
    const int last = lay->graveyard_last - PASS_GRAVEYARD_EDGE_COLS;
    const int top = floor - PASS_GRAVEYARD_ROUTE_ROWS;
    for (int col = first; col <= last; col++) {
        tilemap_set(map, col, top, TILE_SHELF);
    }
    for (int row = top - 1; row < floor; row++) {
        tilemap_set(map, first - 1, row, TILE_LADDER);
        tilemap_set(map, last + 1, row, TILE_LADDER);
    }
    for (int i = 0; i < PASS_GRAVEYARD_PRESENTS; i++) {
        tilemap_set(map, first + (2 * i + 1) * (last - first) / (2 * PASS_GRAVEYARD_PRESENTS) + 1, top - 1, TILE_PRESENT);
    }
    for (int i = 0; i < PASS_TRAVELERS; i++) {                  /* in the middle of five equal parts of the route: a box never stands where one does */
        const int col = first + (2 * i + 1) * (last - first) / (2 * PASS_TRAVELERS);
        (void)villagers_add(&level->villagers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(top * TILE_SIZE) }, i);
    }
    Wind *wind = &level->pass.wind;                              /* the two ice walls break the wind too */
    for (int side = 0; side < 2; side++) {
        const float x = ((float)(side == 0 ? first - 1 : last + 1) + 0.5f) * (float)TILE_SIZE;
        (void)wind_add_shelter(wind, x - (float)(WIND_SHELTER_LEE_COLS * TILE_SIZE), x + (float)TILE_SIZE / 2.0f);
    }
}

void carve_pass(Level *level, const LevelParams *p, uint32_t seed)
{
    Pass *pass = &level->pass;
    PassLayout *layout = &pass->layout;
    TileMap *map = &level->map;
    pass->present = true;
    layout->ravine_first = (int)((float)p->length_cols * PASS_RAVINE_FROM_SHARE);
    layout->summit_first = layout->graveyard_first > 0 ? layout->graveyard_last + 1 : (layout->slope_last > 0 ? layout->slope_last + 1 : layout->ravine_first);
    wind_init(&pass->wind, rng_hash(seed ^ 0x717D0AAu));
    avalanche_init(&pass->avalanche, seed);
    if (layout->slope_first > 0) {
        (void)avalanche_add_zone(&pass->avalanche, layout->slope_first - 6, layout->slope_last + 6, false);
    }
    if (layout->exit_first > 0) {
        (void)avalanche_add_zone(&pass->avalanche, layout->summit_first + 6, layout->exit_first - 14, true);
    }
    lay_lulls(level);
    lay_staff(level);
    lay_ledges(level, seed);
    lay_branches(level, seed);
    lay_sleds(level);
    lay_graveyard(level);
    (void)warps_place(&level->workshop.warps, map, seed, layout->ravine_first, layout->exit_first - PASS_WARP_END_COLS, layout->exit_first - 12, NULL, NULL);
    lay_props(level, seed);
    /* The creatures: along the whole pass, one call each (their crowd thickens along it); the archers stand on the ledges and rocks made above. */
    (void)wanderers_place(&pass->wanderers, map, seed, SPAWN_COL + WANDERER_START_MARGIN_COLS, layout->exit_first - WANDERER_END_MARGIN_COLS, 100);
    (void)swordsmen_place(&pass->swordsmen, map, seed, SPAWN_COL + SWORDSMAN_START_MARGIN_COLS, layout->exit_first - SWORDSMAN_END_MARGIN_COLS, 100);
    (void)archers_place(&pass->archers, map, seed, SPAWN_COL + ARCHER_START_MARGIN_COLS, layout->exit_first - ARCHER_END_MARGIN_COLS, 100);
    (void)icicles_place(&pass->icicles, map, seed, layout->ravine_first, layout->exit_first - 4);
    (void)drifts_place(&pass->drifts, map, seed, SPAWN_COL + 10, layout->exit_first - 4);
    (void)spikes_place(&level->spikes, map, seed, SPAWN_COL + PASS_SPIKE_START_COLS, layout->exit_first - 6, NULL);
}
