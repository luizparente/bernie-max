/*
 * draw_drifts.[ch] - Blizzard Pass's deep snow drifts: soft mounds he wades through slowly. Drawn in front of him, so he is seen to stand in one.
 */
#ifndef BERNIE_DRAW_DRIFTS_H
#define BERNIE_DRAW_DRIFTS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_drifts(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_DRIFTS_H */
