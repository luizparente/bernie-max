/*
 * draw_mine_glints.[ch] - What the dark of Abandoned Mine does not quite hide (the brief: "faint gold cracks in the stone, tiny gold glints in enemy eyes and a subtle outline on platform edges give a bare hint
 * of the surroundings beyond the radius"). Drawn OVER the darkness, additively and dim, and brighter where the light reaches: the hairline gold cracks that thread the rock (the brighter ones mark a
 * hidden room, an ore chest or a drop into the gallery), a pale cool line along the top of every ledge and floor, and the pair of gold pinpoints in the eyes of every creature. Render only.
 */
#ifndef BERNIE_DRAW_MINE_GLINTS_H
#define BERNIE_DRAW_MINE_GLINTS_H

#include <SDL.h>

#include "world/game.h"

/* Is the tile at (col, row) one whose crack shines brighter (a hint of something hidden)? */
bool mine_crack_is_strong(const Game *game, int col, int row);

/* Does a tile at (col, row) have a gold crack at all (about one rock tile in MINE_CRACK_EVERY, fixed by its place)? */
bool mine_tile_has_crack(const Game *game, int col, int row);

void draw_mine_glints(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_MINE_GLINTS_H */
