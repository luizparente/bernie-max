/*
 * draw_side_walls.[ch] - The dark side walls drawn where the camera shows past
 *   the edge of the map.
 */
#include "render/draw_side_walls.h"

#include "core/config.h"
#include "render/draw_util.h"

void draw_side_walls(SDL_Renderer *renderer, const SpriteSheet *sheet,
                     const TileMap *map, int origin_x)
{
    const int left = origin_x - TILE_SIZE;
    const int right = origin_x + map->cols * TILE_SIZE;

    for (int row = 0; row < map->rows; row++) {
        draw_sprite(renderer, sheet, SPRITE_TILE_BRICK_0, left,
                    row * TILE_SIZE, false);
        draw_sprite(renderer, sheet, SPRITE_TILE_BRICK_0, right,
                    row * TILE_SIZE, false);
    }
}
