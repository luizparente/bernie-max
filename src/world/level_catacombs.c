/*
 * level_catacombs.c - See level_catacombs.h.
 */
#include "world/level_catacombs.h"

#include "core/config.h"
#include "core/rng.h"
#include "world/level_builder.h"
#include "world/level_finale.h"

#define TORCH_GAP_MIN 14
#define TORCH_GAP_MAX 22
#define SKULL_GAP_MIN 24
#define SKULL_GAP_MAX 40
#define BONES_GAP_PERCENT 320       /* the heaps are few: a surprise in the dark, not a garrison */

static float col_x(int col)
{
    return ((float)col + 0.5f) * (float)TILE_SIZE;
}

/* The torches and skulls along the way. */
static void furnish_walk(Level *level, Rng *rng)
{
    Finale *f = &level->finale;
    for (int col = 8; col < f->chamber_col - 4; col += rng_range(rng, TORCH_GAP_MIN, TORCH_GAP_MAX)) {
        float floor_y;
        if (level_finale_flat(&level->map, col, 1, &floor_y)) {
            finale_add_prop(f, FPROP_TORCH, col % 7, col_x(col), floor_y, 0);          /* (a torch's post stands on the floor) */
        }
    }
    for (int col = SKULL_GAP_MIN; col < f->chamber_col - 4; col += rng_range(rng, SKULL_GAP_MIN, SKULL_GAP_MAX)) {
        float floor_y;
        if (level_finale_flat(&level->map, col, 1, &floor_y)) {
            finale_add_prop(f, FPROP_SKULL, rng_range(rng, 0, 2), col_x(col), floor_y, 0);
        }
    }
}

/* The chamber: four torches, three skulls, the cage and the hidden door. */
static void furnish_chamber(Level *level)
{
    Finale *f = &level->finale;
    static const int k_torches[] = { 2, 9, 23, 27 };          /* (clear of the cage and of the hidden door) */
    static const int k_skulls[] = { 4, 13, 21 };
    for (int i = 0; i < 4; i++) {
        finale_add_prop(f, FPROP_TORCH, i + 1, col_x(f->chamber_col + k_torches[i]) - 8.0f, f->floor_y, 0);
    }
    for (int i = 0; i < 3; i++) {
        finale_add_prop(f, FPROP_SKULL, i, col_x(f->chamber_col + k_skulls[i]), f->floor_y, 0);
    }
    f->cage_x = (float)((level->map.cols - FINALE_CAGE_FROM_END_COLS) * TILE_SIZE);
    f->passage_x = (float)((level->map.cols - FINALE_PASSAGE_FROM_END_COLS) * TILE_SIZE);
    f->santa_x = f->cage_x - 4.0f;
    f->santa_act = SANTA_ACT_WEARY;
}

void carve_catacombs(Level *level, const LevelParams *p, uint32_t seed)
{
    (void)p;
    level_finale_begin(level, FINALE_CATACOMBS, seed, SEMI_ROUNDS, false);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xCA7AC0Bu));
    furnish_walk(level, &rng);
    furnish_chamber(level);
    wanderers_clear(&level->finale.skeletons);
    (void)wanderers_place(&level->finale.skeletons, &level->map, seed, 30, level->finale.chamber_col - 12, BONES_GAP_PERCENT);
}
