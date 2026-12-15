/*
 * draw_pass_front.[ch] - The nearest things of Blizzard Pass, over everything of the world: ground fog creeping left along the snow (the dark crags and rags at the top corners are gone: the user, 2026-12-14, "weird black stains in the corners"). And the ending: when he crests the ridge (the pole) the clouds part, a column of moonlight falls on the pass, the wind dies and a sleigh runner
 * glints in the snow by the pole (draw_pass_exit, drawn under him with the goal).
 */
#ifndef BERNIE_DRAW_PASS_FRONT_H
#define BERNIE_DRAW_PASS_FRONT_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_pass_front(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int camera_px, int view_w, float time);

/* The moonlight and the sleigh runner at the pole, 0 until he has finished the stage. */
void draw_pass_exit(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_PASS_FRONT_H */
