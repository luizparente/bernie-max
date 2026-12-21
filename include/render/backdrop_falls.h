/*
 * backdrop_falls.[ch] - The scenery behind Arctic Falls: the forest's and the lake's own painters (backdrop_parts.h: the dithered sky, the sun's sphere, two mountain ranges, mist) in the brief's glacial
 *   turquoise, deep teal, snow white and pale blue, under a low golden-pink sun at the upper right (the project's light, not the art pack's upper left) with the mild aurora of Aurora Ridge's sky. The
 *   three layers of the brief: far, a polar sky, the sun, the aurora and jagged ice peaks; middle, THE FALLS, a glacier valley of faceted ice cliffs (slabs lit from the right, strata, snowy crags) with the river
 *   pouring through a notch and tumbling down three tiers, some of it frozen (pale, solid) and some flowing (white, with glints that run down it), foam on every lip and mist at the foot of every tier; near, a low
 *   bank of glassy turquoise ice (the camp's huts are real props on the floor: draw_falls_props.h). Painted once at start-up; only
 *   the glints on the flowing water are drawn each frame.
 */
#ifndef BERNIE_BACKDROP_FALLS_H
#define BERNIE_BACKDROP_FALLS_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { FALLS_BACKDROP_LAYERS = 6 };

typedef struct FallsBackdrop {
    SDL_Texture *sky;                               /* the whole screen: the sky, the low sun */
    SDL_Texture *aurora;                            /* the northern lights, rippled when drawn */
    ParallaxLayer layers[FALLS_BACKDROP_LAYERS];    /* far to near: peaks, mist, the falls, near peaks, low mist, the low ice bank */
    int sun_x;
    int sun_y;
    int view_w;
} FallsBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_falls_create(FallsBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_falls_destroy(FallsBackdrop *backdrop);

/* Draws it all: `camera_px` is the camera's whole-pixel position, `time` the seconds since the game began. */
void backdrop_falls_draw(SDL_Renderer *renderer, const FallsBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

/* The colours of the falls' ice, shared with its tiles and the painters of its machines (turquoise, from the dark of the deep to the white of the rime). */
#define FALLS_ICE_DEEP   0x0d4a5e
#define FALLS_ICE_SHADE  0x2b8aa3
#define FALLS_ICE_BASE   0x5fc4d6
#define FALLS_ICE_LIT    0xa4e8f0
#define FALLS_ICE_RIME   0xe6fbff

#endif /* BERNIE_BACKDROP_FALLS_H */
