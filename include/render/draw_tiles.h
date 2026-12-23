/*
 * draw_tiles.[ch] - The ground, bricks, presents, ladders and their glints,
 *   shaded by depth under the snow (or, in the cave, the brown and grey rock with its glowing cracks). Only reads the map; the floating presents'
 *   hover comes from Fx.
 */
#ifndef BERNIE_DRAW_TILES_H
#define BERNIE_DRAW_TILES_H

#include "presentation/fx.h"
#include "render/sprites.h"

SpriteId tile_sprite(const TileMap *map, int col, int row);

/* The sprite a tile takes in a stage of this theme (what draw_tiles paints). */
SpriteId themed_tile_sprite(const TileMap *map, int col, int row, LevelTheme theme);

/* Rows top .. top + rows - 1 of the ground tiles of `row`, over world pixels [from_x, to_x), painted again just as draw_tiles paints them: what a foot sinking into the floor goes under. */
void draw_ground_rows(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, LevelTheme theme, int row, int from_x, int to_x, int top, int rows, int origin_x);

/* Draws only the columns that can be on screen. */
void draw_tiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const Fx *fx, const TileMap *map, int origin_x,
                int view_w, float time, LevelTheme theme);

#endif /* BERNIE_DRAW_TILES_H */
