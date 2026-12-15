/*
 * bone_ground.[ch] - Where the pass's skeletons may stand (see bone_ground.h).
 */
#include "npc/bone_ground.h"

#include "core/tuning.h"

int bone_top_row(const TileMap *map, int col, bool *brick)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType type = tilemap_get(map, col, row);
        if (type == TILE_GROUND || type == TILE_ICE || type == TILE_BRICK) {
            *brick = type == TILE_BRICK;
            return row;
        }
        if (tile_type_is_solid(type)) {
            return -1;                      /* a present, a crumbling ledge or a belt: not firm */
        }
    }
    return -1;
}

static bool clear_over(const TileMap *map, int col, int row, int air_rows)
{
    for (int up = 1; up <= air_rows; up++) {
        if (row - up < 0 || tilemap_get(map, col, row - up) != TILE_EMPTY) {
            return false;
        }
    }
    return true;
}

bool bone_walk_spot(const TileMap *map, int col, int air_rows, int *row)
{
    bool brick;
    const int first = bone_top_row(map, col, &brick);
    if (first < 0) {
        return false;
    }
    for (int dc = -1; dc <= 1; dc++) {
        bool other;
        if (bone_top_row(map, col + dc, &other) != first || !clear_over(map, col + dc, first, air_rows)) {
            return false;
        }
    }
    *row = first;
    return true;
}

bool bone_perch_spot(const TileMap *map, int col, int *row)
{
    bool brick;
    const int first = bone_top_row(map, col, &brick);
    if (first < 0 || !brick) {
        return false;
    }
    for (int dc = -(ARCHER_PERCH_COLS / 2); dc <= ARCHER_PERCH_COLS / 2; dc++) {
        bool other;
        if (bone_top_row(map, col + dc, &other) != first || !other || !clear_over(map, col + dc, first, ARCHER_AIR_ROWS)) {
            return false;
        }
    }
    *row = first;
    return true;
}
