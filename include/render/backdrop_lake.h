/*
 * backdrop_lake.[ch] - The scenery behind Glimmer Lake: the frozen forest's night repainted as a sunny day. It is made like the
 *   forest's, on purpose (the user, 2026-12-10: the lake looked like a different game): the same painters (backdrop_parts.h) for the sky,
 *   sun (the moon's sphere, warm), clouds, two mountain ranges and mist, in the same seven layers; the pines are the forest's own
 *   trees (sprite_tree.c), small and hazy far off, big and heavy with snow near, with the odd yeti walking along the far ones. Painted
 *   once at start-up and animated by position only; the yetis are small pictures drawn each frame.
 */
#ifndef BERNIE_BACKDROP_LAKE_H
#define BERNIE_BACKDROP_LAKE_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { LAKE_BACKDROP_LAYERS = 7 };

/* How much of the camera's movement the far pines (and the yetis walking along them) follow. */
#define YETI_LAYER_PERCENT 34

typedef struct LakeBackdrop {
    SDL_Texture *sky;                           /* the whole screen: the day sky and the sun */
    ParallaxLayer layers[LAKE_BACKDROP_LAYERS]; /* the forest's seven, far to near: clouds, far mountains, mist, near mountains, far pines, low mist, near pines */
    int sun_x;
    int sun_y;
    int view_w;
} LakeBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_lake_create(LakeBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_lake_destroy(LakeBackdrop *backdrop);

/* Draws it all: `camera_px` is the camera's whole-pixel position, `time` the seconds since the game began. */
void backdrop_lake_draw(SDL_Renderer *renderer, const LakeBackdrop *backdrop, const Lighting *lighting, int camera_px,
                        float time);

enum { LAKE_YETIS = 3 };

#endif /* BERNIE_BACKDROP_LAKE_H */
