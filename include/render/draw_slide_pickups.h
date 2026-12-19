/*
 * draw_slide_pickups.[ch] - What is picked up on the run: the coins (the game's own spinning gold coin, as along every stage's way), the snow-covered gift
 * boxes up on the high arcs (a ribbon, a bow, a cap of snow, bobbing and glinting), and the coins' faint glow so a trail reads from far.
 */
#ifndef BERNIE_DRAW_SLIDE_PICKUPS_H
#define BERNIE_DRAW_SLIDE_PICKUPS_H

#include <SDL.h>

#include "render/lighting.h"
#include "render/slide_view.h"
#include "render/sprites.h"
#include "world/slide_course.h"

void draw_slide_pickups(SDL_Renderer *renderer, const SpriteSheet *sheet, const SlideCourse *course, const SlideView *view, float time);

#endif /* BERNIE_DRAW_SLIDE_PICKUPS_H */
