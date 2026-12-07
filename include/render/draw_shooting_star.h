/*
 * draw_shooting_star.[ch] - The shooting star that crosses the sky now and
 *   then.
 */
#ifndef BERNIE_DRAW_SHOOTING_STAR_H
#define BERNIE_DRAW_SHOOTING_STAR_H

#include <SDL.h>

#include "presentation/fx.h"

/* A shooting star: a bright head with a tail that fades behind it. */
void draw_shooting_star(SDL_Renderer *renderer, const ShootingStar *s);

#endif /* BERNIE_DRAW_SHOOTING_STAR_H */
