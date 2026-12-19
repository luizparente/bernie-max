/*
 * draw_mine_exit.[ch] - The way out of Abandoned Mine: where the shaft's last stair meets the surface bank stands the lift cage that hauls him up into the pale light of day (the brief's ending).
 * `draw_mine_cage` is the cage, in the world under the dark: an iron frame with a plank floor round the goal pole, the hoisting chains going up out of sight, the sleigh runner Santa's trail led to
 * lying in it (a long red runner with a curled tip and brass rivets). `draw_mine_daylight` is the surface light, over the dark: a pale blue-white shaft pouring down from the roof, dithered at its
 * edges, that swells once the pole is touched until the fade. Render only.
 */
#ifndef BERNIE_DRAW_MINE_EXIT_H
#define BERNIE_DRAW_MINE_EXIT_H

#include <SDL.h>

#include "world/game.h"

void draw_mine_cage(SDL_Renderer *renderer, const Game *game, int origin_x, float time);

void draw_mine_daylight(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_MINE_EXIT_H */
