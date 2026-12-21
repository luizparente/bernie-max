/*
 * draw_falls_cave.[ch] - Arctic Falls' Falls Cave: the corridor behind the first wall of the falls is dark inside, a deep turquoise with crystals that glow aqua and a hint of magenta (drawn under the tiles, so
 * the cave's open cells are not the sky); and the cracked wall that closes it (a TILE_FROST_WALL) gets its cracks and the glimmer of the cave behind it (drawn over the tiles). Nothing outside Arctic Falls.
 */
#ifndef BERNIE_DRAW_FALLS_CAVE_H
#define BERNIE_DRAW_FALLS_CAVE_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The cave's dark inside (under the tiles). */
void draw_falls_cave_back(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

/* The cracks and the glimmer on every cracked wall (over the tiles). */
void draw_falls_cave_door(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_FALLS_CAVE_H */
