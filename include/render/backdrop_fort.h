/*
 * backdrop_fort.[ch] - The scenery behind the Snow Fort (the user's brief, 2026-12-20): a twilight sky of violet and soft pink with faint early stars and a pale moon rising, distant snowy peaks;
 * farther fort towers and walls in layered silhouette with tiny lit windows and red banners; the near walls, tall, crenellated, in ice-block masonry, with arrow slits glowing lantern gold and
 * frost-covered torch brackets. The forest's painters (backdrop_parts.c) draw the sky, the moon and the peaks; the fort's silhouettes are this stage's own. The light is from the upper right, the
 * project's rule (the brief's prompt pack says upper left: the project wins).
 */
#ifndef BERNIE_BACKDROP_FORT_H
#define BERNIE_BACKDROP_FORT_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { FORT_BACKDROP_LAYERS = 6, FORT_STARS = 36 };

typedef struct FortBackdrop {
    SDL_Texture *sky;                           /* the whole screen: gradient, early stars, the rising moon */
    ParallaxLayer layers[FORT_BACKDROP_LAYERS]; /* far peaks, haze, distant towers, the fort's walls and keep, mist, the near crenellated walls */
    int moon_x;
    int moon_y;
    int view_w;
} FortBackdrop;

/* Paints everything once. False (everything released) when memory or the renderer fails, or the screen is narrower than MIN_SCREEN_W. */
bool backdrop_fort_create(FortBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_fort_destroy(FortBackdrop *backdrop);

/* Draws it for a camera at `camera_px`. */
void backdrop_fort_draw(SDL_Renderer *renderer, const FortBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_FORT_H */
