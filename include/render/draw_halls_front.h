/*
 * draw_halls_front.[ch] - The nearest things in the Snow Queen's Halls, in front of everything: velvet swags and strands of crystal swaying at the top of the screen, and glints drifting through the air.
 */
#ifndef BERNIE_DRAW_HALLS_FRONT_H
#define BERNIE_DRAW_HALLS_FRONT_H

#include <SDL.h>

#include "render/sprites.h"

void draw_halls_front(SDL_Renderer *renderer, const SpriteSheet *sheet, int camera_px, int view_w, float time);

#endif /* BERNIE_DRAW_HALLS_FRONT_H */
