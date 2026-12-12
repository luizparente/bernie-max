/*
 * backdrop_village.[ch] - The scenery behind Gingerbread Village: the forest's own backdrop in the village's sugar, as the lake's day was made (the same
 *   painters, backdrop_parts.h, the same layers in the same order): a peach and lavender sky with a low sun, whipped-cream clouds, two ranges of chocolate
 *   mountains capped with cream, gingerbread houses with frosted windows, glowing chimneys and a sugar smoke (in place of the far pines), and gumdrop trees
 *   and rock candy (in place of the near ones). The village darkens as it nears the Baron's foundry (`dusk`: every layer is dimmed toward a smoky caramel, in
 *   steps), and the foundry itself rises over the horizon at the very end.
 */
#ifndef BERNIE_BACKDROP_VILLAGE_H
#define BERNIE_BACKDROP_VILLAGE_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum {
    VILLAGE_BACKDROP_LAYERS = 7,
    VILLAGE_CHIMNEYS = 16,          /* the glowing chimneys on the houses' strip, each with a plume of sugar smoke */
    VILLAGE_FOUNDRY_W = 190,        /* the foundry's silhouette: its size in pixels */
    VILLAGE_FOUNDRY_H = 130
};

/* How much of the camera's movement the houses follow. */
#define VILLAGE_HOUSES_LAYER_PERCENT 34

typedef struct VillageBackdrop {
    SDL_Texture *sky;                               /* the whole screen: the sky and the low sun */
    ParallaxLayer layers[VILLAGE_BACKDROP_LAYERS];  /* clouds, far mountains, mist, near mountains, houses, low mist, gumdrop trees */
    SDL_Texture *foundry;                           /* the Baron's foundry on the horizon */
    int chimney_x[VILLAGE_CHIMNEYS];                /* where the chimneys are on the houses' strip (x, and the y of the top) */
    int chimney_y[VILLAGE_CHIMNEYS];
    int chimney_count;
    int sun_x;
    int sun_y;
    int view_w;
} VillageBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_village_create(VillageBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_village_destroy(VillageBackdrop *backdrop);

/*
 * Draws it all: `camera_px` is the camera's whole-pixel position, `time` the seconds since the game began, `dusk` 0 (the bright gate) to 100 (the foundry): how
 * far the day has gone, and `foundry_dx` how far to the right of its resting place the foundry stands (0: the camera is at the end of the level; it is off the
 * screen when it is at least VILLAGE_FOUNDRY_W).
 */
void backdrop_village_draw(SDL_Renderer *renderer, const VillageBackdrop *backdrop, const Lighting *lighting, int camera_px, float time,
                           int dusk, int foundry_dx);

#endif /* BERNIE_BACKDROP_VILLAGE_H */
