/*
 * draw_mine_mouth.[ch] - The way into Abandoned Mine, past the finish pole of Blizzard Pass: a timbered mine mouth in the mountainside, with the old rails running into the dark, a lamp
 * on its lintel, and two amber eyes watching from inside. Scenery only (the pole is still the end of the pass and the next stage starts as it always does), drawn behind Bernie with the
 * other scenery, and only in the pass. Lit from the upper right, the snow of the night on its roof.
 */
#ifndef BERNIE_DRAW_MINE_MOUTH_H
#define BERNIE_DRAW_MINE_MOUTH_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The box it is painted in: it begins MINE_MOUTH_COLS_AFTER_POLE tiles past the pole, is MINE_MOUTH_WIDTH px wide and MINE_MOUTH_HEIGHT tall (a border test checks nothing is painted past it). */
#define MINE_MOUTH_COLS_AFTER_POLE 1
#define MINE_MOUTH_WIDTH           80
#define MINE_MOUTH_HEIGHT          124

void draw_mine_mouth(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_MINE_MOUTH_H */
