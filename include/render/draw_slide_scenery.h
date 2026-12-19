/*
 * draw_slide_scenery.[ch] - What stands beside the run: the far hillside's snow-laden pines (the forest's own sprites, standing IN the hillside's snow), signposts whose arrows point up to a ramp's banner, and the banners themselves (a
 * waving cloth on two poles, chevrons in gold, with a sparkling trail from it down to the ramp), the wooden ramp's rail posts, and the finish pole.
 */
#ifndef BERNIE_DRAW_SLIDE_SCENERY_H
#define BERNIE_DRAW_SLIDE_SCENERY_H

#include <SDL.h>

#include "render/slide_view.h"
#include "render/sprites.h"
#include "world/slide_course.h"

/* The pines of the far hillside (behind everything on the run). */
void draw_slide_hillside_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const SlideCourse *course, const SlideView *view);

/* The signposts, banners with their sparkling trails and the finish pole (in front of the run, behind the sledge). */
void draw_slide_markers(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view, float time);

/* The finish pole alone (the finale draws the pole where it stands, whatever else is hidden). */
void draw_slide_finish_pole(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view, float time);

#endif /* BERNIE_DRAW_SLIDE_SCENERY_H */
