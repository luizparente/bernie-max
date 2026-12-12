/*
 * draw_syrup.[ch] - The syrup in the village's pits: dark caramel under a lit golden crest, a slow wave and a glossy rim, drawn in FRONT of Bernie so he
 * is seen to go under it. (A pit is a column with no floor, as the lake's holes are: world/game_syrup.h.)
 */
#ifndef BERNIE_DRAW_SYRUP_H
#define BERNIE_DRAW_SYRUP_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/tilemap.h"

void draw_syrup(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_SYRUP_H */
