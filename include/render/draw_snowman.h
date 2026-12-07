/*
 * draw_snowman.[ch] - Snowmen, put together every frame from sprite parts and
 *   the pose snowman_pose() gives.
 */
#ifndef BERNIE_DRAW_SNOWMAN_H
#define BERNIE_DRAW_SNOWMAN_H

#include "presentation/fx.h"
#include "render/sprites.h"

void draw_snowmen(SDL_Renderer *renderer, const SpriteSheet *sheet,
                  const Fx *fx, const SnowmanField *snowmen, int origin_x,
                  int view_w);

#endif /* BERNIE_DRAW_SNOWMAN_H */
