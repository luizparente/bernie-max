/*
 * backdrop_cave.[ch] - The scenery behind the cave: a dark wall of brown rock with a warm glow rising from
 *   the lava below, and two strips of rock formations (far and near) sliding past at their own speeds, with the
 *   odd vein of lava showing in them. Painted once at start-up like the forest's backdrop, animated by position
 *   and colour only (the drifting embers are drawn as whole pixels in draw time).
 */
#ifndef BERNIE_BACKDROP_CAVE_H
#define BERNIE_BACKDROP_CAVE_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { CAVE_BACKDROP_LAYERS = 3 };

typedef struct CaveBackdrop {
    SDL_Texture *wall;                          /* the whole screen: rock in the dark, lit from below */
    ParallaxLayer layers[CAVE_BACKDROP_LAYERS]; /* far to near */
    int view_w;
} CaveBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_cave_create(CaveBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_cave_destroy(CaveBackdrop *backdrop);

/* Draws it all: `camera_px` is the camera's whole-pixel position, `time` the seconds since the game began. */
void backdrop_cave_draw(SDL_Renderer *renderer, const CaveBackdrop *backdrop, const Lighting *lighting,
                        int camera_px, float time);

#endif /* BERNIE_BACKDROP_CAVE_H */
