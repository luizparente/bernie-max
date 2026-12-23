/*
 * backdrop_clocktower.[ch] - The scenery behind the Clocktower, three depths as the brief asks, each quieter the farther it is:
 *   far:  the tower's navy brickwork and the BACK of its great clock faces: a brass bezel, translucent cream enamel with the Roman numerals seen backwards, iron spokes, the two jammed hands at
 *         two minutes to midnight, and through the glass a night sky, the moon and the snowy town with its lit windows;
 *   mid:  gear trains in silhouette, slowly turning, hanging weights on their chains and brass-capped beams;
 *   near: bronze pipes with their joints and gauges, riveted girders, chains, engraved plates and bracket lamps with a warm glow.
 * Shafts of light fall from the faces.
 */
#ifndef BERNIE_BACKDROP_CLOCKTOWER_H
#define BERNIE_BACKDROP_CLOCKTOWER_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum {
    CLOCK_BACKDROP_LAYERS = 3,
    CLOCK_COG_KINDS = 3,
    CLOCK_COG_FRAMES = 8,          /* each turned through one tooth in this many steps */
    CLOCK_COGS = 9,                /* on the middle strip */
    CLOCK_LAMPS = 4                /* on the near strip */
};

typedef struct ClockBackdrop {
    SDL_Texture *sky;                                    /* the whole screen: the wall */
    ParallaxLayer layers[CLOCK_BACKDROP_LAYERS];         /* faces, gears, pipes */
    SDL_Texture *cogs[CLOCK_COG_KINDS][CLOCK_COG_FRAMES];
    int lamp_x[CLOCK_LAMPS];                             /* on the near strip */
    int lamp_y[CLOCK_LAMPS];
    int view_w;
} ClockBackdrop;

/* Paints it for a screen `view_w` wide. On failure nothing is left allocated. */
bool backdrop_clocktower_create(ClockBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_clocktower_destroy(ClockBackdrop *backdrop);

void backdrop_clocktower_draw(SDL_Renderer *renderer, const ClockBackdrop *backdrop, const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_CLOCKTOWER_H */
