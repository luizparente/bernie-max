/*
 * backdrop_halls.[ch] - The scenery behind the Snow Queen's Halls, three deep: far, a vault of crystal arches over tall windows onto a pale winter sky where snow drifts down; middle, a long arcade of
 * pillars and mirrored walls hung with silver and lilac banners, chandeliers glowing in it; near, gold-leaf carved pillars, frosted velvet drapes, tall standing mirrors and ice statues. Kept in deep,
 * quiet blues and violets where he plays, so pearl and silver figures stand out against it. Painted once; only the snow, the glows and the slow rainbows move on their own.
 */
#ifndef BERNIE_BACKDROP_HALLS_H
#define BERNIE_BACKDROP_HALLS_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { HALLS_BACKDROP_LAYERS = 3 };

typedef struct HallsBackdrop {
    SDL_Texture *sky;                               /* the whole screen: the dim of the hall */
    ParallaxLayer layers[HALLS_BACKDROP_LAYERS];    /* far to near */
    int view_w;
} HallsBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_halls_create(HallsBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_halls_destroy(HallsBackdrop *backdrop);

/* Draws it all: `camera_px` is the camera's whole-pixel position, `time` the seconds since the game began. */
void backdrop_halls_draw(SDL_Renderer *renderer, const HallsBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_HALLS_H */
