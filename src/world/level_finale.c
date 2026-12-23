/*
 * level_finale.c - See level_finale.h.
 */
#include "world/level_finale.h"

#include "core/config.h"
#include "core/rng.h"

int level_finale_ground_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

bool level_finale_flat(const TileMap *map, int col, int half, float *floor_y)
{
    const int row = level_finale_ground_row(map, col);
    if (row < 1) {
        return false;
    }
    for (int c = col - half; c <= col + half; c++) {
        if (level_finale_ground_row(map, c) != row || tilemap_is_solid(map, c, row - 1) || tilemap_is_solid(map, c, row - 2)) {
            return false;
        }
    }
    *floor_y = (float)(row * TILE_SIZE);
    return true;
}

void level_finale_begin(Level *level, FinaleKind kind, uint32_t seed, int rounds, bool can_summon)
{
    Finale *f = &level->finale;
    f->kind = kind;
    f->phase = FIN_WALK;
    f->chamber_col = level->map.cols - FINALE_CHAMBER_COLS;
    f->left = (float)(f->chamber_col * TILE_SIZE);
    f->right = (float)(level->map.cols * TILE_SIZE);
    const int row = level_finale_ground_row(&level->map, f->chamber_col + 1);
    f->floor_y = (float)((row < 0 ? level->map.rows - 2 : row) * TILE_SIZE);
    f->throw_bernie = f->throw_claire = -1.0f;
    f->santa_dir = -1;
    rng_seed(&f->rng, rng_hash(seed ^ 0x57A27A1Eu));
    witch_boss_init(&f->witch, rng_hash(seed ^ 0xB0550000u), f->left, f->right, f->floor_y, rounds, can_summon);
}
