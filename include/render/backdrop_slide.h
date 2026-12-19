/*
 * backdrop_slide.[ch] - The scenery behind Glacier Slide: a bright alpine morning (the user's brief, 2026-12-18): icy blue overhead warming to snow white
 * and sunrise coral at the horizon, a low sun, pink clouds, far peaks lit coral, a distant lake, mist, and ridges of pines. Made with the forest's and
 * the lake's own painters (backdrop_parts.h) in a sunrise palette, as everywhere. The run is a descent, so the far scenery holds still on the screen
 * and only slides along with the camera's x (a mountain a day away does not move as he slides down); what moves with him is the hillside beside the
 * run (draw_slide_scenery.h), which belongs to the world.
 */
#ifndef BERNIE_BACKDROP_SLIDE_H
#define BERNIE_BACKDROP_SLIDE_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { SLIDE_BACKDROP_LAYERS = 6 };

typedef struct SlideBackdrop {
    SDL_Texture *sky;                               /* the whole screen: the bands, the sun and the pale snow haze at its foot */
    ParallaxLayer layers[SLIDE_BACKDROP_LAYERS];    /* far to near: pink clouds, peaks, the lake, mist, far ridge of pines, near ridge of pines */
    int sun_x;
    int sun_y;
    int view_w;
} SlideBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_slide_create(SlideBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_slide_destroy(SlideBackdrop *backdrop);

/* Draws it all: `camera_px` is the camera's whole-pixel x, `time` the seconds since the game began (the clouds drift). */
void backdrop_slide_draw(SDL_Renderer *renderer, const SlideBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_SLIDE_H */
