/*
 * draw_rings.[ch] - Reindeer Stables' paddock rings: a timber post on the bank with an arm over the gap, a chain and an iron ring hanging from it (it sways a little at rest), and, while he swings, the golden rope from the ring to his hands.
 * Everything he can hang on is painted (the class rule: what the engine lets him stand on or touch is drawn). Light from the upper right.
 */
#ifndef BERNIE_DRAW_RINGS_H
#define BERNIE_DRAW_RINGS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_rings(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_RINGS_H */
