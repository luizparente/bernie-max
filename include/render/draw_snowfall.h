/*
 * draw_snowfall.[ch] - The falling snow in three depths, behind the action and
 *   in front of it.
 */
#ifndef BERNIE_DRAW_SNOWFALL_H
#define BERNIE_DRAW_SNOWFALL_H

#include <SDL.h>

#include "presentation/fx.h"

/* Which layers of falling snow to draw: behind the action, or in front of it. */
typedef enum SnowPass {
    SNOW_BEHIND,    /* the far and middle layers */
    SNOW_IN_FRONT   /* the near layer, big flakes drifting past the camera */
} SnowPass;

void draw_snowfall(SDL_Renderer *renderer, const Fx *fx, int camera_px,
                   SnowPass pass);

#endif /* BERNIE_DRAW_SNOWFALL_H */
