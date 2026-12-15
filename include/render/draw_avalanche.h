/*
 * draw_avalanche.[ch] - Blizzard Pass's giant snowballs (rolling, with a few that carry skulls and bones, and the ones breaking against a wall) and the warning a ball is coming: a shadow darkening the right edge of the screen.
 */
#ifndef BERNIE_DRAW_AVALANCHE_H
#define BERNIE_DRAW_AVALANCHE_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* One ball, painted per pixel: lit from the upper right, rolling (`roll` radians), with bones in it when `bones`; its middle at screen (sx, sy), falling apart by `burst` (0 whole .. 1 gone). */
void draw_snowball_at(SDL_Renderer *renderer, int sx, int sy, float roll, bool bones, int variant, float burst);

void draw_avalanche(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

/* The warning: the edge of the screen darkens where a ball will come in (over everything of the world, under the HUD). */
void draw_avalanche_warning(SDL_Renderer *renderer, const Game *game, int view_w);

#endif /* BERNIE_DRAW_AVALANCHE_H */
