/*
 * draw_hot_geysers.[ch] - The springs' geysers (the game's GeyserField, in the springs' dress): a crusted mouth on the floor that idles with a thread of steam, a surface that bubbles and spits
 * as the warning, then a roaring column of scalding water with a crown of spray.
 */
#ifndef BERNIE_DRAW_HOT_GEYSERS_H
#define BERNIE_DRAW_HOT_GEYSERS_H

#include <SDL.h>

#include "world/game.h"

void draw_hot_geysers(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_GEYSERS_H */
