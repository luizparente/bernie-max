/*
 * level_builder.[ch] - What the level generator builds with: the Builder (map,
 *   parameters, its own random stream, the column it has reached) and the layout
 *   constants every part of the generator shares.
 */
#include "world/level_builder.h"

#include "core/config.h"

int surface_row(const Builder *b)
{
    return BASE_SURFACE_ROW - b->elevation;
}

void put_ground_column(Builder *b, int col)
{
    for (int row = surface_row(b); row < LEVEL_ROWS; row++) {
        tilemap_set(b->map, col, row, TILE_GROUND);
    }
}
