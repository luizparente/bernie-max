/*
 * draw_side_walls.[ch] - The dark side walls drawn where the camera shows past
 *   the edge of the map.
 */
#ifndef BERNIE_DRAW_SIDE_WALLS_H
#define BERNIE_DRAW_SIDE_WALLS_H

#include "render/sprites.h"
#include "world/tree.h"

/*
 * The engine treats everything beyond the map's left and right edges as solid
 * wall. When the map is a few pixels narrower than the screen, draw that wall
 * so the world visibly ends where Bernie stops.
 */
void draw_side_walls(SDL_Renderer *renderer, const SpriteSheet *sheet,
                     const TileMap *map, int origin_x);

#endif /* BERNIE_DRAW_SIDE_WALLS_H */
