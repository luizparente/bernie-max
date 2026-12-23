/*
 * level_cemetery.c - See level_cemetery.h.
 */
#include "world/level_cemetery.h"

#include "core/config.h"
#include "core/rng.h"
#include "world/level_finale.h"

/* The kinds of headstone (render/draw_tombs.h's TombKind, by number): all but the angel and the bones are common. */
#define TOMB_OBELISK_LOOK 2
#define TOMB_ANGEL_LOOK 5
#define TOMB_BONES_LOOK 6
#define OBELISK_TOP_PX 40.0f
#define BRANCH_X_PX 34.0f
#define BRANCH_UP_PX 68.0f
#define MAUSOLEUM_PERCH_X_PX 20.0f
#define MAUSOLEUM_PERCH_UP_PX 62.0f
#define GHOST_UP_PX 46.0f
#define BONES_GAP_PERCENT 260

static float col_x(int col)
{
    return ((float)col + 0.5f) * (float)TILE_SIZE;
}

/* Headstones every few steps; now and then a mausoleum, a dead tree or a run of railing where the ground is flat enough, with a crow on some of them. */
static void furnish(Level *level, Rng *rng)
{
    Finale *f = &level->finale;
    CrowField *crows = &f->crows;
    int next_crow = 14, col = 6;
    while (col < f->chamber_col - 2) {
        float floor_y;
        const int pick = rng_range(rng, 0, 9);
        if (pick == 0 && level_finale_flat(&level->map, col, 3, &floor_y)) {
            finale_add_prop(f, FPROP_MAUSOLEUM, 0, col_x(col), floor_y, 0);
            if (col >= next_crow) {
                (void)crows_add(crows, (Vec2){ col_x(col) - MAUSOLEUM_PERCH_X_PX, floor_y - MAUSOLEUM_PERCH_UP_PX }, FACING_LEFT);
                next_crow = col + CEMETERY_CROW_SPACING_COLS;
            }
            col += 7;
        } else if (pick <= 2 && level_finale_flat(&level->map, col, 1, &floor_y)) {
            const int look = rng_range(rng, 0, 1);
            finale_add_prop(f, FPROP_TREE, look, col_x(col), floor_y, 0);
            if (col >= next_crow) {
                (void)crows_add(crows, (Vec2){ col_x(col) + (look != 0 ? BRANCH_X_PX : -BRANCH_X_PX), floor_y - BRANCH_UP_PX }, FACING_LEFT);
                next_crow = col + CEMETERY_CROW_SPACING_COLS;
            }
            col += 5;
        } else if (pick == 3 && level_finale_flat(&level->map, col, 2, &floor_y)) {
            finale_add_prop(f, FPROP_RAILING, 0, col_x(col) - 32.0f, floor_y, 64);
            col += 5;
        } else if (level_finale_flat(&level->map, col, 1, &floor_y)) {
            const int look = rng_range(rng, 0, TOMB_BONES_LOOK);
            finale_add_prop(f, FPROP_TOMB, look, col_x(col), floor_y, 0);
            if (look == TOMB_OBELISK_LOOK && col >= next_crow) {
                (void)crows_add(crows, (Vec2){ col_x(col), floor_y - OBELISK_TOP_PX }, FACING_LEFT);
                next_crow = col + CEMETERY_CROW_SPACING_COLS;
            }
            col += rng_range(rng, 3, 6);
        } else {
            col += 2;
        }
    }
}

/* The last ground: trees at its sides, the angel and a few stones behind. */
static void furnish_arena(Level *level)
{
    Finale *f = &level->finale;
    static const struct {
        int col, look;
    } k_stones[] = { { 4, TOMB_ANGEL_LOOK }, { 9, TOMB_OBELISK_LOOK }, { 15, 3 }, { 21, 0 } };
    finale_add_prop(f, FPROP_TREE, 0, col_x(f->chamber_col + 1), f->floor_y, 0);
    finale_add_prop(f, FPROP_TREE, 1, col_x(f->chamber_col + FINALE_CHAMBER_COLS - 3), f->floor_y, 0);
    finale_add_prop(f, FPROP_RAILING, 0, col_x(f->chamber_col + 6), f->floor_y, 160);
    for (int i = 0; i < 4; i++) {
        finale_add_prop(f, FPROP_TOMB, k_stones[i].look, col_x(f->chamber_col + k_stones[i].col), f->floor_y, 0);
    }
}

static void haunt(Level *level, Rng *rng)
{
    Finale *f = &level->finale;
    ghosts_clear(&f->ghosts);
    for (int col = 36; col < f->chamber_col - 10; col += CEMETERY_GHOST_SPACING_COLS + rng_range(rng, -6, 6)) {
        float floor_y = (float)((level->map.rows - 2) * TILE_SIZE);
        const int row = level_finale_ground_row(&level->map, col);
        if (row > 0) {
            floor_y = (float)(row * TILE_SIZE);
        }
        (void)ghosts_add(&f->ghosts, (Vec2){ col_x(col), floor_y - GHOST_UP_PX });
    }
}

void carve_cemetery(Level *level, const LevelParams *p, uint32_t seed)
{
    (void)p;
    level_finale_begin(level, FINALE_CEMETERY, seed, FINAL_ROUNDS, true);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xCE3E7E21u));
    crows_clear(&level->finale.crows);
    furnish(level, &rng);
    furnish_arena(level);
    haunt(level, &rng);
    wanderers_clear(&level->finale.skeletons);
    (void)wanderers_place(&level->finale.skeletons, &level->map, seed, 30, level->finale.chamber_col - 12, BONES_GAP_PERCENT);
}
