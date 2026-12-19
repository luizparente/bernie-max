/*
 * draw_slide_ground.[ch] - The mountain itself: the snow of the run (lit from the upper right, a bright rim, bands of ever bluer shade down to the foot
 * of the screen, wind-carved dashes that flow past and sell the speed), the far hillside above it that carries the pines and lift posts, and the
 * parts of the run that are not packed snow: blue ice (slick, glinting), soft powder, wooden half-pipes, a ramp's planks on their struts, the crevasse
 * under a ramp's flight (ice walls falling into the blue dark) and the finale's chute.
 */
#ifndef BERNIE_DRAW_SLIDE_GROUND_H
#define BERNIE_DRAW_SLIDE_GROUND_H

#include <SDL.h>

#include "render/slide_view.h"
#include "world/slide_course.h"

/* The height of the far hillside above the run's ground line at world x, px (what the pines stand in: a pine's `lift` is its share of this height). */
float slide_hillside_height(float x);

/* World y of the run's own line at x: the ground, and over a crevasse the line its two banks make (what the far hillside stands on, so it never sinks into the gorge and leaves a hole above it). */
float slide_run_line_y(const SlideCourse *course, float x);

/* The hillside above the run's line, down to the bottom of the screen (behind the props, the obstacles and the run, which are painted over it): nothing of the sky shows below its top edge. */
void draw_slide_hillside(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view);

/* The run: every screen column from its ground line down. `time` moves the glints. */
void draw_slide_ground(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view, float time);

#endif /* BERNIE_DRAW_SLIDE_GROUND_H */
