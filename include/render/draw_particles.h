/*
 * draw_particles.[ch] - Fx particles: snow dust, vapour, sparkles, flecks and
 *   smoke.
 */
#ifndef BERNIE_DRAW_PARTICLES_H
#define BERNIE_DRAW_PARTICLES_H

#include "presentation/fx.h"
#include "render/sprites.h"

void draw_particles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                    const Fx *fx, int origin_x);

/* The same for a scene whose camera also moves up and down (Glacier Slide): `origin_y` is added to every particle's y. */
void draw_particles_over(SDL_Renderer *renderer, const SpriteSheet *sheet,
                         const Fx *fx, int origin_x, int origin_y);

#endif /* BERNIE_DRAW_PARTICLES_H */
