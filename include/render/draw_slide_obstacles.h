/*
 * draw_slide_obstacles.[ch] - What is in the way: the standing stones, rocks, ice blocks and snowmen (sprite_slide.h), half sunk in the snow so a slope never
 * leaves one floating, and what is left when one breaks: an ice block's glittering shards, and the snowman's burst (a white flash, a ring of snow, lumps
 * of coal, the carrot flung farthest and spinning, the scarf fluttering down, the hat tumbling), all a pure function of the seconds since it broke.
 */
#ifndef BERNIE_DRAW_SLIDE_OBSTACLES_H
#define BERNIE_DRAW_SLIDE_OBSTACLES_H

#include <SDL.h>

#include "render/slide_view.h"
#include "render/sprites.h"
#include "world/slide_course.h"

/* How long a broken thing's pieces are drawn, seconds. */
#define SLIDE_BREAK_SHOW 1.1f

/* The standing ones (draw before the run: the snow covers their feet). */
void draw_slide_obstacles(SDL_Renderer *renderer, const SpriteSheet *sheet, const SlideCourse *course, const SlideView *view);

/* The broken ones' pieces (draw after the run: they fly over the snow). */
void draw_slide_breaks(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view);

#endif /* BERNIE_DRAW_SLIDE_OBSTACLES_H */
