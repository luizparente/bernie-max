/*
 * draw_night_cottage.[ch] - A Christmas cottage seen from the street at night: timbered walls, a steep roof under thick snow with icicles and a string of coloured lights, warm mullioned
 * windows with their shutters, a door with its wreath, a chimney smoking; and the village church with its spire and clock (the user, 2026-12-22: "the houses in the final santa ride can
 * also be improved A LOT"). `haze` 0..256 fades a farther one into the night.
 */
#ifndef BERNIE_DRAW_NIGHT_COTTAGE_H
#define BERNIE_DRAW_NIGHT_COTTAGE_H

#include <SDL.h>
#include <stdint.h>

typedef struct Cottage {
    int wide, wall, rise;       /* the walls' width and height, the roof's height over them */
    uint32_t seed;              /* its colours and fittings */
    int haze;
} Cottage;

/* `x` is the left wall, `base` the ground. */
void draw_night_cottage(SDL_Renderer *renderer, int x, int base, const Cottage *cottage, float time);

void draw_night_church(SDL_Renderer *renderer, int x, int base, int haze, float time);

/* A colour as it looks `haze` 0..256 deep in the night air. */
uint32_t night_haze(uint32_t rgb, int haze);

#endif /* BERNIE_DRAW_NIGHT_COTTAGE_H */
