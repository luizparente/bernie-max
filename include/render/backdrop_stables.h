/*
 * backdrop_stables.[ch] - The scenery behind Reindeer Stables: a midnight-indigo night with a low moon and a mild aurora, far peaks, a moonlit valley of dark pines with a village's lit windows, the
 * barns themselves (a timber frame with frosted windows glowing lantern amber, a tall silo, a windmill), low mist and the thick posts, beams and hanging harness near the camera. Made from the forest's own
 * parts (sky bands, orb, aurora, mountains, pines, mist) in the stables' palette, and painted once; every strip repeats seamlessly.
 */
#ifndef BERNIE_BACKDROP_STABLES_H
#define BERNIE_BACKDROP_STABLES_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { STABLES_BACKDROP_LAYERS = 5 };

typedef struct StablesBackdrop {
    SDL_Texture *sky;                           /* the whole screen: the night's gradient, the stars, the moon and its halo */
    SDL_Texture *aurora;                        /* the curtains (backdrop_aurora.h) */
    ParallaxLayer layers[STABLES_BACKDROP_LAYERS];  /* far peaks, the pine valley and its village, the barns, mist, the near posts and beams */
    int moon_x;
    int moon_y;
    int view_w;
} StablesBackdrop;

/* Paints everything once. False (everything released) when memory or the renderer fails, or the screen is narrower than MIN_SCREEN_W. */
bool backdrop_stables_create(StablesBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_stables_destroy(StablesBackdrop *backdrop);

/* Draws it for a camera at `camera_px`. */
void backdrop_stables_draw(SDL_Renderer *renderer, const StablesBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_STABLES_H */
