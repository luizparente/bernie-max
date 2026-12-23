/*
 * draw_hot_drips.[ch] - The falling snowmelt (the game's IcicleField, in the springs' dress): each icicle hangs from an eroded bamboo spout with a cap of snow, a bead of water swells on its tip
 * and falls to the floor in rhythm; the icicle itself shakes and drops as every icicle of the game does.
 */
#ifndef BERNIE_DRAW_HOT_DRIPS_H
#define BERNIE_DRAW_HOT_DRIPS_H

#include <SDL.h>

#include "world/game.h"

void draw_hot_drips(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_DRIPS_H */
