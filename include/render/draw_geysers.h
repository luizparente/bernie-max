/*
 * draw_geysers.[ch] - The freezing geysers: a mound of frosted ice with a dark mouth; while it bubbles (the warning) bubbles and mist rise, more and higher as it grows; then a jet shoots up, slim at the neck and swelling to a crown of hurled spray and winking ice crystals, with a hot white streaking core, a lit right edge, a shaded left one and foam at the vent.
 */
#ifndef BERNIE_DRAW_GEYSERS_H
#define BERNIE_DRAW_GEYSERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* How far from a geyser's middle its picture reaches sideways: the mound, the swelling crown, the spray (a border test checks it). */
#define GEYSER_DRAW_REACH_PX 30

void draw_geysers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_GEYSERS_H */
