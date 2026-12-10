/*
 * backdrop_aurora.[ch] - The northern lights: shimmering curtains of light, painted once and rippled and pulsed when drawn, one slice at a
 *   time. They were the forest's sky's alone; Aurora Ridge's sunny sky has them too, milder (the user, 2026-12-10: "nice and mild aurora
 *   borealis"), so they are one painter with the strength a parameter: the same curtains in the same colours everywhere.
 */
#ifndef BERNIE_BACKDROP_AURORA_H
#define BERNIE_BACKDROP_AURORA_H

#include <SDL.h>

#define BACKDROP_AURORA_H 84
#define BACKDROP_AURORA_BASE_Y 20           /* the forest's: where the curtains hang from */
#define BACKDROP_AURORA_ALPHA_MIN 20        /* ...and how strongly they shine, at the dimmest... */
#define BACKDROP_AURORA_ALPHA_SPAN 58       /* ...and the brightest above that */

/* The curtains for a screen `width` wide, as an additive texture; NULL (after printing why) on failure. */
SDL_Texture *backdrop_aurora_make(SDL_Renderer *renderer, int width);

/* Draws them from `base_y` down, `alpha_min` + a pulse of up to `alpha_span` bright, at `time` seconds. */
void backdrop_aurora_draw(SDL_Renderer *renderer, SDL_Texture *aurora, int view_w, int base_y, int alpha_min, int alpha_span, float time);

#endif /* BERNIE_BACKDROP_AURORA_H */
