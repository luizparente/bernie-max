/*
 * level_stables.c - What makes a level Reindeer Stables (see level_stables.h).
 */
#include "world/level_stables.h"

#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "world/level_builder.h"

/* How much of its plain weight each hazard keeps in each part of the stables, in percent: the yard is open snow with fences and troughs (blocks) and a gap or two; the hall is timber floor, stall
 * tops (blocks), rafter beams (bars) and open trapdoors (pits); the paddock has the wide gaps its ring anchors swing across; the last run to the gates has none. */
static const int k_zone_percent[STABLES_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                         pit  step block bar  field thin crevasse */
    [STABLES_ZONE_YARD]    = { 60,  70,  130,  0,   0,    0,   0 },
    [STABLES_ZONE_HALL]    = { 70,  60,  150,  110, 0,    100, 0 },
    [STABLES_ZONE_PADDOCK] = { 360, 40,  90,   30,  0,    0,   0 },
    [STABLES_ZONE_EXIT]    = { 0,   0,   0,    0,   0,    0,   0 },
};

StablesZone stables_zone_at(int col, int length_cols)
{
    if (col >= length_cols - STABLES_EXIT_COLS) {
        return STABLES_ZONE_EXIT;
    }
    const float share = (float)col / (float)length_cols;
    if (share < STABLES_YARD_TO_SHARE) {
        return STABLES_ZONE_YARD;
    }
    return share < STABLES_HALL_TO_SHARE ? STABLES_ZONE_HALL : STABLES_ZONE_PADDOCK;
}

int stables_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[stables_zone_at(b->col, b->params->length_cols)][kind] / 100;
}

/* ---- The parts laid in once -------------------------------------------------- */

bool stables_loft_due(const Builder *b, const StablesLayout *layout, int limit)
{
    return layout->loft_first == 0 && (float)b->col / (float)b->params->length_cols >= STABLES_LOFT_FROM_SHARE &&
           b->col + b->elevation * 3 + STABLES_LOFT_COLS + b->params->flat_min_cols <= limit &&
           b->col + b->elevation * 3 + STABLES_LOFT_COLS <= (int)((float)b->params->length_cols * STABLES_HALL_TO_SHARE);       /* the loft is always inside the barn */
}

void stables_emit_loft(Builder *b, StablesLayout *layout)
{
    while (b->elevation > 0) {                                          /* the floor comes down to the base first: the deck's ladders are measured from it */
        b->elevation--;
        emit_flat(b, 3, false);
    }
    layout->loft_first = b->col;
    layout->loft_last = b->col + STABLES_LOFT_COLS - 1;
    emit_flat(b, STABLES_LOFT_COLS, false);
}

void stables_emit_exit(Builder *b, StablesLayout *layout)
{
    layout->exit_first = b->col;
}

/* ---- What is laid on the finished floor ------------------------------------------ */

/* The hayloft: a deck of one-way boards STABLES_LOFT_ROWS over the floor of its stretch, a ladder up every STABLES_LOFT_LADDER_GAP columns (a ladder's top stands one tile over the deck, through a board),
 * and stacks of hay bales (a block one row high) on the deck, STABLES_LOFT_BALE_GAP_MIN..MAX apart. */
static void lay_loft(Level *level, uint32_t seed)
{
    TileMap *map = &level->map;
    StablesLayout *lay = &level->stables.layout;
    if (lay->loft_first == 0) {
        return;
    }
    const int deck = BASE_SURFACE_ROW - STABLES_LOFT_ROWS;
    const int first = lay->loft_first + STABLES_LOFT_MARGIN_COLS;
    const int last = lay->loft_last - STABLES_LOFT_MARGIN_COLS;
    for (int col = first; col <= last; col++) {
        tilemap_set(map, col, deck, TILE_SHELF);
    }
    for (int col = first; col <= last; col += STABLES_LOFT_LADDER_GAP) {
        for (int row = deck - 1; row < BASE_SURFACE_ROW; row++) {
            if (row != deck) {
                tilemap_set(map, col, row, TILE_LADDER);
            }
        }
    }
    for (int row = deck - 1; row < BASE_SURFACE_ROW; row++) {           /* a ladder at the far end too, so the way down is as short as the way up */
        if (row != deck) {
            tilemap_set(map, last, row, TILE_LADDER);
        }
    }
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x4A1F7B01u));
    int col = first + STABLES_LOFT_BALE_GAP_MIN;
    while (col < last - 4) {
        if (tilemap_get(map, col, deck - 1) == TILE_EMPTY && tilemap_get(map, col, deck) == TILE_SHELF) {
            tilemap_set(map, col, deck - 1, TILE_BRICK);                // a bale on the boards
        }
        col += rng_range(&rng, STABLES_LOFT_BALE_GAP_MIN, STABLES_LOFT_BALE_GAP_MAX);
    }
    lay->reins_col = last - 3;
    const Vec2 peg = { ((float)lay->reins_col + 0.5f) * (float)TILE_SIZE, (float)(deck * TILE_SIZE) };     /* the Golden Reins hang on a peg, standing on the deck at its far end */
    fire_lantern_pickup_set(&level->lantern, peg);
    level->lantern.reins = true;
}

/* The paddock's iron rings: over every gap of STABLES_RING_PIT_MIN_COLS or more past the hayloft, on the arm of a post that stands on the bank before it (nothing floats). */
static void lay_rings(Level *level)
{
    const TileMap *map = &level->map;
    RingField *rings = &level->stables.rings;
    const StablesLayout *lay = &level->stables.layout;
    rings_clear(rings);
    if (lay->loft_last == 0) {
        return;                                                         /* no loft, no Reins: no use for rings */
    }
    int col = lay->loft_last + 2;
    while (col < lay->exit_first - 6) {
        if (tilemap_is_solid(map, col, BASE_SURFACE_ROW)) {
            col++;
            continue;
        }
        int end = col;
        while (end + 1 < lay->exit_first && !tilemap_is_solid(map, end + 1, BASE_SURFACE_ROW)) {
            end++;
        }
        if (end - col + 1 >= STABLES_RING_PIT_MIN_COLS) {
            int floor_row = 0;
            while (floor_row < LEVEL_ROWS && !tilemap_is_solid(map, col - 1, floor_row)) {
                floor_row++;
            }
            const float floor_y = (float)(floor_row * TILE_SIZE);
            const float mid_x = (float)(col + end + 1) * (float)TILE_SIZE / 2.0f;
            (void)rings_add(rings, (Vec2){ mid_x, floor_y - (float)(STABLES_RING_HEIGHT_ROWS * TILE_SIZE) }, ((float)(col - 1) + 0.5f) * (float)TILE_SIZE, floor_y);
        }
        col = end + 1;
    }
}

/* Columns of rotted boards (thin ice, down to the bottom row) in a stretch. */
static int rotted_columns(const TileMap *map, int first, int last)
{
    int n = 0;
    for (int col = first; col <= last; col++) {
        n += tilemap_get(map, col, LEVEL_ROWS - 1) == TILE_THIN_ICE ? 1 : 0;
    }
    return n;
}

/* The row of the first ground tile of a column from the roof down (the floor's top), or -1 when the column is not plain ground there (a block, a ladder, a board, a gap). */
static int floor_top(const TileMap *map, int col)
{
    for (int row = 0; row < LEVEL_ROWS; row++) {
        const TileType type = tilemap_get(map, col, row);
        if (type == TILE_EMPTY) {
            continue;
        }
        return type == TILE_GROUND && row >= BASE_SURFACE_ROW - 3 && tilemap_get(map, col, row - 1) == TILE_EMPTY && tilemap_get(map, col, row - 2) == TILE_EMPTY && tilemap_get(map, col, row - 3) == TILE_EMPTY ? row : -1;
    }
    return -1;
}

/* Is there STABLES_ROTTEN_FIELD_COLS of floor from `col` on at one height with three rows of open air over it? Its row, or -1. */
static int plain_floor(const TileMap *map, int col)
{
    const int row = floor_top(map, col);
    for (int c = col + 1; c < col + STABLES_ROTTEN_FIELD_COLS && row >= 0; c++) {
        if (floor_top(map, c) != row) {
            return -1;
        }
    }
    return row;
}

/* The hall's floor always has rotted boards: when the roll of the hazards left it with fewer than STABLES_ROTTEN_MIN_COLS columns, fields of them are laid on the nearest plain floor to the hall's 35%, 55% and 75% marks. */
static void lay_rotted(Level *level)
{
    TileMap *map = &level->map;
    const StablesLayout *lay = &level->stables.layout;
    const int first = lay->hall_first + STABLES_CALF_FIRST_MARGIN_COLS;
    const int last = (lay->loft_first > 0 ? lay->loft_first : lay->paddock_first) - STABLES_CALF_LAST_MARGIN_COLS - STABLES_ROTTEN_FIELD_COLS;
    static const int k_marks[3] = { 35, 55, 75 };
    for (int m = 0; m < 3 && rotted_columns(map, lay->hall_first, lay->paddock_first) < STABLES_ROTTEN_MIN_COLS; m++) {
        const int mark = first + (last - first) * k_marks[m] / 100;
        for (int reach = 0; reach <= last - first; reach++) {
            const int col = mark + (reach % 2 == 0 ? reach / 2 : -(reach + 1) / 2);
            const int row = col < first || col > last ? -1 : plain_floor(map, col);
            if (row < 0) {
                continue;
            }
            for (int i = 0; i < STABLES_ROTTEN_FIELD_COLS; i++) {
                const bool rib = i % (LAKE_THIN_PATCH_COLS + LAKE_THIN_RIB_COLS) >= LAKE_THIN_PATCH_COLS;
                for (int r = row; r < LEVEL_ROWS; r++) {
                    tilemap_set(map, col + i, r, rib ? TILE_GROUND : TILE_THIN_ICE);
                }
            }
            break;
        }
    }
}

void carve_stables(Level *level, const LevelParams *p, uint32_t seed)
{
    Stables *stables = &level->stables;
    StablesLayout *layout = &stables->layout;
    stables->present = true;
    layout->hall_first = (int)((float)p->length_cols * STABLES_YARD_TO_SHARE);
    layout->paddock_first = layout->loft_last > 0 ? layout->loft_last + 1 : (int)((float)p->length_cols * STABLES_HALL_TO_SHARE);
    lay_loft(level, seed);
    lay_rings(level);
    lay_rotted(level);
    const int calves_last = (layout->loft_first > 0 ? layout->loft_first : layout->paddock_first) - STABLES_CALF_LAST_MARGIN_COLS;
    (void)villagers_place(&level->villagers, &level->map, seed, layout->hall_first + STABLES_CALF_FIRST_MARGIN_COLS, calves_last, VILLAGER_COUNT);     /* five calves in locked stalls along the hall */
    /* The creatures: one call each, over the whole stage (their crowd thickens along it); the brutes begin in the hall, the crows over the beams and the loft. */
    const int last = layout->exit_first - 4;
    (void)scarecrows_place(&stables->scarecrows, &level->map, seed, SPAWN_COL + SCARECROW_START_MARGIN_COLS, last - SCARECROW_END_MARGIN_COLS, 100, SPAWN_COL, last);
    (void)crows_place(&stables->crows, &level->map, seed, SPAWN_COL + CROW_START_MARGIN_COLS, last - CROW_END_MARGIN_COLS, 100, SPAWN_COL, last);
    (void)brutes_place(&stables->brutes, &level->map, seed, SPAWN_COL + BRUTE_START_MARGIN_COLS, last - BRUTE_END_MARGIN_COLS, 100, SPAWN_COL, last);
}
