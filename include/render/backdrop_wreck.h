/*
 * backdrop_wreck.[ch] - The scenery behind the Icebound Wreck (the user's brief, 2026-12-18): a frozen bay at pale dawn, icy teal and pale blue with a rim of gold and rose at the
 * horizon, frost white, dark wood and tarnished brass. Far to near: the sky with a low sun and its halo, a few fading stars and a mild aurora; far icebergs and peaks; the wrecks
 * of other ships standing off in the ice (their masts leaning, their sails torn); the great leaning masts, torn sails and rigging of this ship; the near hull ribs and frozen chains. The
 * forest's painters (backdrop_parts.c) draw the sky and the peaks; the rest is this wreck's own. The light is from the upper right, the project's rule (the brief's prompt pack says
 * upper left: the project wins).
 */
#ifndef BERNIE_BACKDROP_WRECK_H
#define BERNIE_BACKDROP_WRECK_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { WRECK_BACKDROP_LAYERS = 6, WRECK_STARS = 24 };

typedef struct WreckBackdrop {
    SDL_Texture *sky;                           /* the whole screen: gradient, the low sun, a few stars */
    SDL_Texture *aurora;                        /* the curtains (backdrop_aurora.h) */
    ParallaxLayer layers[WRECK_BACKDROP_LAYERS];    /* far peaks, haze, wrecks standing off, masts and sails, mist, hull ribs and chains */
    int sun_x;
    int sun_y;
    int view_w;
} WreckBackdrop;

/* Paints everything once. False (everything released) when memory or the renderer fails, or the screen is narrower than MIN_SCREEN_W. */
bool backdrop_wreck_create(WreckBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_wreck_destroy(WreckBackdrop *backdrop);

/* Draws it for a camera at `camera_px`. */
void backdrop_wreck_draw(SDL_Renderer *renderer, const WreckBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_WRECK_H */
