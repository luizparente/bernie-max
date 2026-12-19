/*
 * draw_wreck_slide_way.[ch] - The way on past the pole of the Icebound Wreck: the start of Glacier Slide (the user, 2026-12-19: "hook this up to the tail of the last stage" and "add the
 * sledge... after Bernie and Claire cross the pole, they both jump right on the sledge and slide off to the right"). A trail-post with a board that says SLIDE and a red rag, a drift at its
 * foot, the kids' wooden sledge waiting on the ice SLEDGE_OFF_PARKED_PX past the pole with two grooves running off from its nose to the right. Once the stage is won the same sledge
 * (render/draw_sledge.c) is drawn where world/game_sledge_off.h has it: empty while they hop on, then with Bernie and Claire on it, running off to the right. Only in the wreck; lit from the
 * upper right.
 */
#ifndef BERNIE_DRAW_WRECK_SLIDE_WAY_H
#define BERNIE_DRAW_WRECK_SLIDE_WAY_H

#include <SDL.h>

#include "presentation/fx.h"
#include "render/sprites.h"
#include "world/game.h"

/* The box the standing scenery is painted in (the post, the drift and the grooves; the sledge has its own SLEDGE_PICTURE_RADIUS box): it begins SLIDE_WAY_LEFT_DX px past the pole's middle, is
 * SLIDE_WAY_WIDTH wide and SLIDE_WAY_HEIGHT tall above the floor (a border test checks nothing else is painted). */
#define SLIDE_WAY_LEFT_DX  4
#define SLIDE_WAY_WIDTH    84
#define SLIDE_WAY_HEIGHT   52

void draw_wreck_slide_way(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_WRECK_SLIDE_WAY_H */
