/*
 * backdrop_pass.[ch] - The scenery behind Blizzard Pass (the user's brief, 2026-12-14): a moonlit mountain pass in midnight navy, indigo, silver-blue and bone white, with teal and amber
 * for accents. Far to near: the sky with a HUGE moon and its halo and the stars (some twinkle), the aurora's slow shimmer, far peaks, snow walls with bent dead pines and a ruined
 * watchtower whose one window burns amber, near icy cliffs hung with icicles and dead trees with bones in their branches. The forest's painters (backdrop_parts.c) draw the sky and peaks;
 * the rest is this pass's own. The light is from the upper right, the project's rule (the brief's prompt pack says upper left: the project wins).
 */
#ifndef BERNIE_BACKDROP_PASS_H
#define BERNIE_BACKDROP_PASS_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { PASS_BACKDROP_LAYERS = 5, PASS_STARS = 70 };

typedef struct PassBackdrop {
    SDL_Texture *sky;                           /* the whole screen: gradient, stars, the moon and its halo */
    SDL_Texture *aurora;                        /* the curtains (backdrop_aurora.h) */
    ParallaxLayer layers[PASS_BACKDROP_LAYERS]; /* far peaks, haze, snow walls with the tower, mist, near cliffs */
    int moon_x;
    int moon_y;
    int tower_x;                                /* the watchtower's window on its strip (the glow follows its scroll) */
    int tower_y;
    int view_w;
    int star_x[PASS_STARS];
    int star_y[PASS_STARS];
} PassBackdrop;

bool backdrop_pass_create(PassBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_pass_destroy(PassBackdrop *backdrop);

void backdrop_pass_draw(SDL_Renderer *renderer, const PassBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_PASS_H */
