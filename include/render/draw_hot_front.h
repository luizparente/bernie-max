/*
 * draw_hot_front.[ch] - The springs' foreground, passing faster than the play: dark rock silhouettes low at the edges of the way, wisps of steam along the foot of the screen, droplets rising and snowflakes melting into them.
 */
#ifndef BERNIE_DRAW_HOT_FRONT_H
#define BERNIE_DRAW_HOT_FRONT_H

#include <SDL.h>

#include "render/sprites.h"

void draw_hot_front(SDL_Renderer *renderer, const SpriteSheet *sheet, int camera_px, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_FRONT_H */
