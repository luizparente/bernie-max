/*
 * draw_projectiles.[ch] - Snowballs and thrown candy canes in flight (Bernie's
 *   and the snowmen's pools).
 */
#ifndef BERNIE_DRAW_PROJECTILES_H
#define BERNIE_DRAW_PROJECTILES_H

#include "presentation/bernie_anim.h"
#include "render/sprites.h"

void draw_projectiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                      const ProjectilePool *pool, int origin_x);

#endif /* BERNIE_DRAW_PROJECTILES_H */
