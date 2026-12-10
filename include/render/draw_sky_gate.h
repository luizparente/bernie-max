/*
 * draw_sky_gate.[ch] - The finish of Aurora Ridge: a gate in the open sky, a shimmering column of gold light the height of the screen between two
 *   chequered caps, that the plane flies through (the pole's place in the other stages; the sparkles on it are fx_goal's). It pulses.
 */
#ifndef BERNIE_DRAW_SKY_GATE_H
#define BERNIE_DRAW_SKY_GATE_H

#include <SDL.h>

#include "world/game.h"

#define SKY_GATE_HALF_W 7       /* the column's reach each side of the line he has to cross, px */

void draw_sky_gate(SDL_Renderer *renderer, const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_SKY_GATE_H */
