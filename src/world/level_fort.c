/*
 * level_fort.c - What makes a level the Snow Fort (see level_fort.h).
 */
#include "world/level_fort.h"
#include "world/level_fort_pockets.h"
#include "world/level_fort_props.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "items/fire_lantern.h"
#include "npc/bone_ground.h"
#include "world/level_builder.h"

/* How much of its plain weight each hazard keeps in each part of the fort, in percent: the ramparts are open snow with barricades, walls and moats; the courtyard is a wide flat floor with a few ice blocks and nothing else (a zone of all zeros would end the generator);
 * the maze's lid is one level (its walls are laid in by the carve) and the open landing after it has a few towers; the battlements are all gaps between towers and merlons; the keep and the last run are laid flat. */
static const int k_zone_percent[FORT_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                          pit  step block bar  field thin crevasse */
    [FORT_ZONE_RAMPARTS]   = { 60,  40,  130,  100, 0,    0,   110 },
    [FORT_ZONE_COURTYARD]  = { 0,   0,   40,   0,   0,    0,   0 },
    [FORT_ZONE_MAZE]       = { 40,  30,  120,  60,  0,    0,   0 },
    [FORT_ZONE_BATTLEMENT] = { 90,  70,  130,  80,  0,    0,   140 },
    [FORT_ZONE_KEEP]       = { 0,   0,   0,    0,   0,    0,   0 },
    [FORT_ZONE_EXIT]       = { 0,   0,   0,    0,   0,    0,   0 },
};

FortZone fort_zone_at(int col, int length_cols)
{
    if (col >= length_cols - FORT_EXIT_COLS) {
        return FORT_ZONE_EXIT;
    }
    const float share = (float)col / (float)length_cols;
    if (share < FORT_COURTYARD_FROM_SHARE) {
        return FORT_ZONE_RAMPARTS;
    }
    if (share < FORT_MAZE_FROM_SHARE) {
        return FORT_ZONE_COURTYARD;
    }
    if (share < FORT_BATTLEMENT_FROM_SHARE) {
        return FORT_ZONE_MAZE;
    }
    return share < FORT_KEEP_FROM_SHARE ? FORT_ZONE_BATTLEMENT : FORT_ZONE_KEEP;
}

int fort_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[fort_zone_at(b->col, b->params->length_cols)][kind] / 100;
}

/* ---- The parts laid in once -------------------------------------------------- */

/* The lid's own row: the surface of the maze's floor. */
static int lid_row(void)
{
    return BASE_SURFACE_ROW - FORT_LID_ELEVATION;
}

bool fort_maze_due(const Builder *b, const FortLayout *layout, int limit)
{
    return layout->maze_first == 0 && (float)b->col / (float)b->params->length_cols >= FORT_MAZE_FROM_SHARE &&
           b->col + FORT_LID_ELEVATION * FORT_STAIR_STEP_COLS + FORT_MAZE_COLS + b->params->flat_min_cols <= limit;
}

/* One hatch in the lid at `col0`: FORT_HATCH_COLS open onto the dungeon, a rope ladder up from its floor at the left edge. */
static void carve_hatch(Builder *b, FortLayout *layout, int col0)
{
    for (int dc = 0; dc < FORT_HATCH_COLS; dc++) {
        tilemap_set(b->map, col0 + dc, lid_row(), TILE_EMPTY);
    }
    for (int row = lid_row() - 1; row < BASE_SURFACE_ROW; row++) {
        tilemap_set(b->map, col0, row, TILE_LADDER);
    }
    if (layout->gap_count < MAX_FORT_GAPS) {
        layout->gaps[layout->gap_count++] = (FortGap){ col0, FORT_HATCH_COLS, lid_row(), FORT_GAP_HATCH };
    }
}

void fort_emit_maze(Builder *b, FortLayout *layout)
{
    layout->stair_first = b->col;
    while (b->elevation < FORT_LID_ELEVATION) {                         /* the stair up into the maze */
        b->elevation++;
        emit_flat(b, FORT_STAIR_STEP_COLS, false);
    }
    const int first = b->col;
    layout->maze_first = first;
    layout->maze_last = first + FORT_MAZE_COLS - 1;
    const int roof = lid_row() - FORT_ROOF_ABOVE_ROWS;
    for (int c = 0; c < FORT_MAZE_COLS; c++) {
        for (int row = 0; row <= roof; row++) {
            tilemap_set(b->map, first + c, row, TILE_BRICK);            // the roof: the fort's mass over the corridor
        }
        tilemap_set(b->map, first + c, lid_row(), TILE_GROUND);         // the lid
        for (int row = BASE_SURFACE_ROW; row < LEVEL_ROWS; row++) {
            tilemap_set(b->map, first + c, row, TILE_GROUND);           // the dungeon's floor
        }
    }
    int pos = 0;
    layout->maze_spans = 0;
    int span = FORT_MAZE_EDGE_COLS + rng_range(&b->rng, FORT_MAZE_SPAN_MIN_COLS, FORT_MAZE_SPAN_MAX_COLS);
    for (;;) {
        if (pos + span + FORT_HATCH_COLS + FORT_MAZE_SPAN_MIN_COLS > FORT_MAZE_COLS - FORT_MAZE_EDGE_COLS || layout->maze_spans >= MAX_FORT_SPANS - 1) {
            span = FORT_MAZE_COLS - pos;                                // the last stretch runs on to the end
            layout->span_first[layout->maze_spans] = first + pos;
            layout->span_cols[layout->maze_spans++] = span;
            break;
        }
        layout->span_first[layout->maze_spans] = first + pos;
        layout->span_cols[layout->maze_spans++] = span;
        carve_hatch(b, layout, first + pos + span);
        pos += span + FORT_HATCH_COLS;
        span = rng_range(&b->rng, FORT_MAZE_SPAN_MIN_COLS, FORT_MAZE_SPAN_MAX_COLS);
    }
    b->col += FORT_MAZE_COLS;
}

bool fort_keep_due(const Builder *b, const FortLayout *layout, int limit)
{
    return layout->maze_first > 0 && layout->keep_first == 0 && (float)b->col / (float)b->params->length_cols >= FORT_KEEP_FROM_SHARE &&
           b->col + (FORT_LID_ELEVATION + 1) * FORT_STAIR_STEP_COLS + (FORT_KEEP_TIERS + 1) * FORT_KEEP_TIER_COLS <= limit;
}

void fort_emit_keep(Builder *b, FortLayout *layout, int limit)
{
    layout->keep_first = b->col;
    while (b->elevation > 0) {                                          /* the stair down into the inner ward */
        b->elevation--;
        emit_flat(b, FORT_STAIR_STEP_COLS, false);
    }
    const int tier_cols = (limit - b->col) / (FORT_KEEP_TIERS + 1);     /* the ward, then each tier up: the same width */
    emit_flat(b, tier_cols, false);
    for (int tier = 0; tier < FORT_KEEP_TIERS; tier++) {
        layout->keep_tier_first[tier] = b->col;
        b->elevation += FORT_KEEP_RISE_ROWS;
        emit_flat(b, tier == FORT_KEEP_TIERS - 1 ? limit - b->col : tier_cols, false);
    }
}

void fort_emit_exit(Builder *b, FortLayout *layout)
{
    layout->exit_first = b->col;
}

/* ---- Moats ------------------------------------------------------------------- */

static void record_gap(FortLayout *layout, int first_col, int cols, int row, FortGapKind kind)
{
    if (layout->gap_count < MAX_FORT_GAPS) {
        layout->gaps[layout->gap_count++] = (FortGap){ first_col, cols, row, kind };
    }
}

void fort_emit_moat(Builder *b, int cols)
{
    const int roll = rng_range(&b->rng, 0, 99);
    if (roll < 25) {                                                    /* ice floes */
        record_gap(&b->fort_layout, b->col, cols, surface_row(b), FORT_GAP_FLOES);
        emit_slabs(b, cols, TILE_ICE, FORT_PLATE_COLS, FORT_PLATE_GAP_MIN_COLS, FORT_PLATE_GAP_MAX_COLS, 0);
    } else if (roll < 55) {                                             /* crumbling snow-brick ledges: they go FORT_CRUMBLE_SECONDS after the first step */
        record_gap(&b->fort_layout, b->col, cols, surface_row(b), FORT_GAP_LEDGES);
        emit_slabs(b, cols, TILE_THIN_ICE, FORT_PLATE_COLS, FORT_PLATE_GAP_MIN_COLS, FORT_PLATE_GAP_MAX_COLS, 0);
    } else if (roll < 80) {                                             /* a frozen drawbridge a lever box lowers (carve_fort builds it) */
        record_gap(&b->fort_layout, b->col, cols, surface_row(b), FORT_GAP_BRIDGE);
    } else {                                                            /* a sliding ice block on a rail (carve_fort builds it) */
        record_gap(&b->fort_layout, b->col, cols, surface_row(b), FORT_GAP_SLIDER);
    }
}

/* ---- What is laid on the finished floor ------------------------------------------ */

/* The ice-glazed ramparts: in patches along the battlement run, the top of the walkway turns to slick ice (the brief's "slippery ice-glazed ramparts"). */
static void glaze_ramparts(Level *level, uint32_t seed)
{
    TileMap *map = &level->map;
    const FortLayout *lay = &level->fort.layout;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x61A2ED01u));
    int col = lay->battlement_first;
    while (col < lay->keep_first) {
        const int len = rng_range(&rng, FORT_GLAZE_MIN_COLS, FORT_GLAZE_MAX_COLS);
        if (rng_percent(&rng, FORT_GLAZE_PERCENT)) {
            for (int c = col; c < col + len && c < lay->keep_first; c++) {
                bool brick;
                const int top = bone_top_row(map, c, &brick);
                if (top >= 0 && !brick && tilemap_get(map, c, top) == TILE_GROUND && tilemap_get(map, c, top - 1) == TILE_EMPTY) {
                    tilemap_set(map, c, top, TILE_ICE);
                }
            }
        }
        col += len + rng_range(&rng, FORT_GLAZE_GAP_MIN_COLS, FORT_GLAZE_GAP_MAX_COLS);
    }
}

/* The moats the generator left: a drawbridge (and its lever box on the near bank) in some, a sliding ice block on a rail across others. Floes and ledges are tiles already. */
static void lay_moat_machines(Level *level)
{
    Fort *fort = &level->fort;
    for (int i = 0; i < fort->layout.gap_count; i++) {
        const FortGap *gap = &fort->layout.gaps[i];
        if (gap->kind == FORT_GAP_BRIDGE) {
            (void)drawbridges_add(&fort->bridges, gap->first_col, gap->cols, gap->surface_row);
        } else if (gap->kind == FORT_GAP_SLIDER) {
            const float top = (float)(gap->surface_row * TILE_SIZE);
            const float from = (float)(gap->first_col * TILE_SIZE);                                  /* flush with the near bank at one end and the far bank at the other: the block never enters either */
            const float to = (float)((gap->first_col + gap->cols - FORT_SLIDER_COLS) * TILE_SIZE);
            (void)movers_add(&level->workshop.movers, MOVER_CATWALK, (Vec2){ from, top }, (Vec2){ to, top }, (float)(FORT_SLIDER_COLS * TILE_SIZE), (float)i * 1.7f);
        }
    }
}

/* A portcullis across the maze's corridor in some of its spans (beyond the first hatch's ladder), with its lever box two columns before it. */
static void lay_portcullises(Level *level, uint32_t seed)
{
    Fort *fort = &level->fort;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x90A7C011u));
    const int roof = BASE_SURFACE_ROW - FORT_LID_ELEVATION - FORT_ROOF_ABOVE_ROWS;
    for (int s = 0; s < fort->layout.maze_spans; s++) {
        const int first = fort->layout.span_first[s];
        const int cols = fort->layout.span_cols[s];
        if (cols < 8 || !rng_percent(&rng, FORT_PORTCULLIS_PER_SPAN)) {
            continue;
        }
        const int col = first + 5 + rng_range(&rng, 0, cols - 8);
        (void)portcullises_add(&fort->gates, col, roof + 1, FORT_ROOF_ABOVE_ROWS - 1, rng_float(&rng, 0.0f, PORTCULLIS_OPEN_TIME));
    }
}

/* The pups: FORT_PUPS of the dungeon's cells (the spans under the lid), each in an ice-barred cell on the dungeon floor. */
static void lay_pups(Level *level, uint32_t seed)
{
    const FortLayout *lay = &level->fort.layout;
    if (lay->maze_spans <= 0) {
        return;
    }
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x9095EED5u));
    const int n = lay->maze_spans < FORT_PUPS ? lay->maze_spans : FORT_PUPS;
    for (int k = 0; k < n; k++) {
        const int s = k * lay->maze_spans / n;                          /* spread over the spans, from the first to the last */
        const int col = lay->span_first[s] + lay->span_cols[s] / 2 + rng_range(&rng, -2, 2);
        (void)villagers_add(&level->villagers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(BASE_SURFACE_ROW * TILE_SIZE) }, k % VILLAGER_VARIANTS);
    }
}

/* Barney's cell: the one nearest the middle of the maze that no lamp post stands before (they light the middle of each span, level_fort_props.c). */
static int barney_cell(const Level *level)
{
    const FortLayout *lay = &level->fort.layout;
    const int count = villagers_count(&level->villagers);
    for (int i = 0; i < count; i++) {
        const int k = count / 2 + (i % 2 == 0 ? i / 2 : -(i + 1) / 2);
        const int s = k * lay->maze_spans / count;
        const float lamp = ((float)lay->span_first[s] + (float)lay->span_cols[s] * 0.5f) * (float)TILE_SIZE;
        if (fabsf(level->villagers.items[k].feet.x - lamp) >= BARNEY_CELL_CLEAR_PX) {
            return k;
        }
    }
    return count / 2;
}

/* The creatures: each from a stream of its own, one call along the whole fort (the crowd thickens along it); the scouts keep to the battlements and the keep. */
static void lay_creatures(Level *level, uint32_t seed)
{
    Fort *fort = &level->fort;
    const int last = fort->layout.exit_first;
    (void)snowlings_place(&fort->snowlings, &level->map, seed, SPAWN_COL + SNOWLING_START_MARGIN_COLS, last - SNOWLING_END_MARGIN_COLS, 100);
    (void)ice_knights_place(&fort->knights, &level->map, seed, fort->layout.courtyard_first + KNIGHT_START_MARGIN_COLS / 2, last - KNIGHT_END_MARGIN_COLS, 100);
    (void)kite_scouts_place(&fort->kites, &level->map, seed, fort->layout.battlement_first - KITE_START_MARGIN_COLS / 2, last - KITE_END_MARGIN_COLS, 100);
}

/* The Holly Shield on its weapon rack at the far end of the courtyard: the last flat floor before the stair into the maze. No creature stands within FORT_SHIELD_CLEAR_COLS of it. */
static void lay_shield(Level *level)
{
    FortLayout *lay = &level->fort.layout;
    for (int col = lay->stair_first - FORT_SHIELD_FROM_STAIR_COLS; col > lay->courtyard_first + 4; col--) {
        int row;
        if (bone_walk_spot(&level->map, col, 4, &row)) {
            lay->shield_col = col;
            fire_lantern_pickup_set(&level->lantern, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) });
            level->lantern.shield = true;
            return;
        }
    }
}

static void clear_around_shield(Fort *fort)
{
    if (fort->layout.shield_col <= 0) {
        return;
    }
    const float x = ((float)fort->layout.shield_col + 0.5f) * (float)TILE_SIZE;
    const float reach = (float)(FORT_SHIELD_CLEAR_COLS * TILE_SIZE);
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        Snowling *s = &fort->snowlings.items[i];
        s->active = s->active && fabsf(s->home_x - x) > reach;
    }
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        IceKnight *k = &fort->knights.items[i];
        k->active = k->active && fabsf(k->home_x - x) > reach;
    }
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        KiteScout *k = &fort->kites.items[i];
        k->active = k->active && fabsf(k->home_x - x) > reach;
    }
}

void carve_fort(Level *level, const LevelParams *p, uint32_t seed)
{
    Fort *fort = &level->fort;
    FortLayout *layout = &fort->layout;
    fort->present = true;
    layout->courtyard_first = (int)((float)p->length_cols * FORT_COURTYARD_FROM_SHARE);
    layout->battlement_first = layout->maze_last > 0 ? layout->maze_last + 1 : (int)((float)p->length_cols * FORT_BATTLEMENT_FROM_SHARE);
    if (layout->keep_first == 0) {
        layout->keep_first = layout->exit_first;
    }
    glaze_ramparts(level, seed);
    lay_shield(level);
    lay_moat_machines(level);
    lay_portcullises(level, seed);
    lay_pups(level, seed);
    fort->barney_cell = barney_cell(level);
    (void)fort_pockets_place(level, seed, NULL);
    (void)catapults_place(&fort->catapults, &level->map, seed, layout->battlement_first, layout->keep_first - 4);
    (void)icicles_place(&fort->icicles, &level->map, seed, fort->layout.maze_first, fort->layout.maze_last);
    (void)spikes_place(&level->spikes, &level->map, seed, SPAWN_COL + FORT_SPIKE_START_COLS, fort->layout.exit_first - 6, NULL);
    lay_creatures(level, seed);
    clear_around_shield(fort);
    (void)fort_props_lay(level, seed);
}
