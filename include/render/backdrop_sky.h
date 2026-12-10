/*
 * backdrop_sky.[ch] - The scenery behind Aurora Ridge: high up in a sunny blue sky, with a sea of cloud far below and the peaks of the ridge
 *   poking out of it, and a mild aurora over it all (the user, 2026-12-10: "the sky is sunny blue, and with occasional clouds, nice and mild aurora
 *   borealis too"). Made like the forest's and the lake's on purpose: the same painters (backdrop_parts.h) for sky, sun, clouds, mountains and mist
 *   and the same aurora (backdrop_aurora.h), only the colours and the arrangement are the sky's. Painted once at start-up; the clouds drift by
 *   themselves, so the air is never still, and slide past with the camera at the speed of their distance.
 */
#ifndef BERNIE_BACKDROP_SKY_H
#define BERNIE_BACKDROP_SKY_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { SKY_BACKDROP_LAYERS = 6 };

typedef struct SkyBackdrop {
    SDL_Texture *sky;                           /* the whole screen: the blue, the sun and the pale cloud sea at its foot */
    SDL_Texture *aurora;                        /* the curtains, additive */
    ParallaxLayer layers[SKY_BACKDROP_LAYERS];  /* far to near: high clouds, ridge, mist, clouds at his height, the far and the near cloud sea */
    ParallaxLayer front;                        /* the foreground clouds, big and quick, that pass IN FRONT of the plane */
    int sun_x;
    int sun_y;
    int view_w;
} SkyBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_sky_create(SkyBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_sky_destroy(SkyBackdrop *backdrop);

/* The foreground clouds: drawn after the plane and everything of the world (the user, 2026-12-10: "some clouds pass by layered in front of the plane"). Few, big and
 * moving faster than the sky behind them (they are nearest), so they sweep across the plane now and then and leave it clear in between. */
void backdrop_sky_draw_front(SDL_Renderer *renderer, const SkyBackdrop *backdrop, int camera_px, float time);

/* Draws it all: `camera_px` is the camera's whole-pixel position, `time` the seconds since the game began. */
void backdrop_sky_draw(SDL_Renderer *renderer, const SkyBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_SKY_H */
