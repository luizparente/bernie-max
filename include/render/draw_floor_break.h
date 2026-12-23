/*
 * draw_floor_break.[ch] - The floor of the Halls giving way under them (world/game_dark_hole.h): the cracks that spread from between their feet, then the hole (draw_dark_hole.h).
 */
#ifndef BERNIE_DRAW_FLOOR_BREAK_H
#define BERNIE_DRAW_FLOOR_BREAK_H

#include <SDL.h>

#include "world/game.h"

/* Draws over the tiles and under the two of them; nothing until the floor starts to crack. */
void draw_floor_break(SDL_Renderer *renderer, const Game *game, int camera_px);

#endif /* BERNIE_DRAW_FLOOR_BREAK_H */
