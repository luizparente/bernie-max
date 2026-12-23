/*
 * backdrop_hotsprings.[ch] - The valley of the Hot Springs at sunset, made with the game's own backdrop painters (backdrop_parts.h: the dithered sky, the sun's sphere and halo, clouds, mountain
 * ranges, mist) in the brief's rose, peach and jade. Far: the sunset sky, the low sun at the upper right, rose-gold clouds, two snow-capped ridges and plumes of steam rising between them.
 * Middle: terraced jade pools spilling into one another, the old bathhouses with snowy upswept roofs, red pillars, lit paper windows and lanterns under their eaves, and banks of fog. Near: dark
 * volcanic rock, snow-laden pines, bamboo and steaming cracks, down to the foot of the screen. Painted once; only the lanterns' glow and the rising vapour are drawn each frame.
 */
#ifndef BERNIE_BACKDROP_HOTSPRINGS_H
#define BERNIE_BACKDROP_HOTSPRINGS_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { HOT_BACKDROP_LAYERS = 8 };

typedef struct HotspringsBackdrop {
    SDL_Texture *sky;
    ParallaxLayer layers[HOT_BACKDROP_LAYERS];
    int sun_x;
    int sun_y;
    int view_w;
} HotspringsBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_hotsprings_create(HotspringsBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_hotsprings_destroy(HotspringsBackdrop *backdrop);

/* Draws it all: `camera_px` is the camera's whole-pixel position, `time` the seconds since the game began. */
void backdrop_hotsprings_draw(SDL_Renderer *renderer, const HotspringsBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_HOTSPRINGS_H */
