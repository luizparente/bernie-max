/*
 * draw_hot_movers.[ch] - What he rides over the hot water (the game's movers): a mossy floating log (CATWALK), a lashed raft with red posts (LIFT) and a wooden deck lifted on a geyser's column
 * (PISTON). Each is drawn exactly over the mover's box, its walking surface on the box's top row.
 */
#ifndef BERNIE_DRAW_HOT_MOVERS_H
#define BERNIE_DRAW_HOT_MOVERS_H

#include <SDL.h>

#include "world/game.h"

void draw_hot_movers(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_MOVERS_H */
