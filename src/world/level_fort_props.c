/*
 * level_fort_props.[ch] - Lays the Snow Fort's scenery (see level_fort_props.h).
 */
#include "world/level_fort_props.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "world/level_builder.h"

#define MAX_HAZARD_COLS 480

typedef struct Hazards {
    int cols[MAX_HAZARD_COLS];
    int count;
} Hazards;

static void note(Hazards *hazards, int col)
{
    if (hazards->count < MAX_HAZARD_COLS) {
        hazards->cols[hazards->count++] = col;
    }
}

/* Where something that hurts or opens ground stands: a torch keeps clear of every one. */
static void collect_hazards(const Level *level, Hazards *hazards)
{
    const Fort *fort = &level->fort;
    for (int i = 0; i < MAX_ICICLES; i++) {
        if (fort->icicles.items[i].active) {
            note(hazards, (int)(fort->icicles.items[i].x / (float)TILE_SIZE));
        }
    }
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        if (fort->catapults.items[i].active) {
            note(hazards, (int)(fort->catapults.items[i].x / (float)TILE_SIZE));
        }
    }
    for (int i = 0; i < MAX_SPIKES; i++) {
        const Spike *spike = &level->spikes.items[i];
        if (spike->active) {
            note(hazards, (int)(spike->feet.x / (float)TILE_SIZE));
            note(hazards, (int)(spike->feet.x / (float)TILE_SIZE) + spike->tiles - 1);
        }
    }
    for (int i = 0; i < fort->layout.gap_count; i++) {
        const FortGap *gap = &fort->layout.gaps[i];
        note(hazards, gap->first_col);
        note(hazards, gap->first_col + gap->cols / 2);
        note(hazards, gap->first_col + gap->cols - 1);
    }
}

/* Drops the props added since `from` that stand within `reach` px of x (the shield's rack keeps its own space). */
static void clear_near(FortPropField *props, int from, float x, float reach)
{
    int kept = from;
    for (int i = from; i < props->count; i++) {
        if (fabsf(props->items[i].x - x) > reach) {
            props->items[kept++] = props->items[i];
        }
    }
    props->count = kept;
}

static float dungeon_y(void)
{
    return (float)(BASE_SURFACE_ROW * TILE_SIZE);
}

/* The dungeon: tally marks beside each cell, a torch lighting it, and the footprints and drag marks that lead to the pup in it. */
static void lay_dungeon(Level *level)
{
    FortPropField *props = &level->fort.props;
    const FortLayout *lay = &level->fort.layout;
    for (int s = 0; s < lay->maze_spans; s++) {
        const float first = (float)(lay->span_first[s] * TILE_SIZE);
        const float width = (float)(lay->span_cols[s] * TILE_SIZE);
        (void)fort_props_add(props, FORT_PROP_TALLY, first + width * 0.28f, dungeon_y(), s % FORT_PROP_VARIANTS);
        (void)fort_props_add(props, FORT_PROP_TORCH, first + width * 0.5f, dungeon_y(), s % FORT_PROP_VARIANTS);
        (void)fort_props_add(props, FORT_PROP_FOOTPRINTS, first + width * 0.7f, dungeon_y(), s % FORT_PROP_VARIANTS);
    }
}

int fort_props_lay(Level *level, uint32_t seed)
{
    Fort *fort = &level->fort;
    FortPropField *props = &fort->props;
    const FortLayout *lay = &fort->layout;
    const TileMap *map = &level->map;
    fort_props_clear(props);
    Hazards hazards;
    hazards.count = 0;
    collect_hazards(level, &hazards);
    const int open_first = SPAWN_COL + 8;
    /* The open ground is two stretches: before the maze and after it. */
    const int stretch_first[2] = { open_first, lay->maze_last + 6 };
    const int stretch_last[2] = { lay->maze_first - 6, lay->exit_first - 4 };

    int from = props->count;                                            /* the courtyard's dummies and racks */
    (void)fort_props_scatter(props, map, seed, FORT_PROP_DUMMY, lay->courtyard_first + 6, lay->stair_first - 8, 12, 20);
    (void)fort_props_scatter(props, map, seed, FORT_PROP_RACK, lay->courtyard_first + 6, lay->stair_first - 8, FORT_RACK_GAP_MIN_COLS, FORT_RACK_GAP_MAX_COLS);
    clear_near(props, from, ((float)lay->shield_col + 0.5f) * (float)TILE_SIZE, (float)(FORT_SHIELD_CLEAR_COLS * TILE_SIZE));
    (void)fort_props_scatter(props, map, seed, FORT_PROP_KEEP_OUT, lay->stair_first - 6, lay->stair_first - 2, 60, 60);
    lay_dungeon(level);
    for (int z = 0; z < 2; z++) {
        /* the lamps first: they mark the calm stretches, so the flags and the clutter give way to them (FORT_PROP_APART_COLS) */
        (void)fort_props_scatter_torches(props, map, seed + (uint32_t)z, stretch_first[z], stretch_last[z], FORT_TORCH_GAP_MIN_COLS, FORT_TORCH_GAP_MAX_COLS, hazards.cols, hazards.count);
        const FortPropKind ground[] = { FORT_PROP_SNOWBALLS, FORT_PROP_SHOVEL, FORT_PROP_BUCKET, FORT_PROP_SLED };
        for (size_t k = 0; k < sizeof ground / sizeof ground[0]; k++) {
            (void)fort_props_scatter(props, map, seed, ground[k], stretch_first[z], stretch_last[z], FORT_GROUND_PROP_GAP_MIN, FORT_GROUND_PROP_GAP_MAX);
        }
        (void)fort_props_scatter(props, map, seed, FORT_PROP_STANDARD, stretch_first[z], stretch_last[z], FORT_STANDARD_GAP_MIN_COLS, FORT_STANDARD_GAP_MAX_COLS);
        (void)fort_props_scatter(props, map, seed, FORT_PROP_FOOTPRINTS, stretch_first[z], stretch_last[z], FORT_GROUND_PROP_GAP_MIN * 2, FORT_GROUND_PROP_GAP_MAX * 2);
    }
    return props->count;
}
