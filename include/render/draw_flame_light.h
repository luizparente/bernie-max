/*
 * draw_flame_light.[ch] - The light of a held or standing flame (the user, 2026-12-18: "improve the fire lamp and its glow to be more elite AAA... then apply the same glowy effect to the magic torch";
 * and, when the first pass grew the glow, "I didn't mean increase its radius. I meant the same radius, but make the glow effect better"). So EVERYTHING here stays inside the radius the old glow had
 * (FLAME_LAMP 15 px, the mine's lamps; FLAME_TORCH 24 px, the Miner's Torch): what is better is the light, not how far it goes. Two calls, one either side of the thing that burns:
 *   flame_light_under(): three nested layers of light, an ember-red rim, an amber body and (over the thing, below) a gold one, each in eight brightness steps (the old glow had four or five, a coarse speckle),
 *                        breathing with a two-sine flicker; and, for a flame that stands on something, a pool of warm light on the ground;
 *   flame_light_over():  drawn after the lantern or torch is painted: a white-gold heart, a cross of light whose arms are a pixel thick and thin to dots at their tips, a diagonal twinkle now and then, and
 *                        embers that lift off and gutter out, none of them leaving the radius.
 * Everything is a quantised, Bayer-dithered additive light or a handful of whole pixels: nothing is smoothed or feathered. Render only.
 */
#ifndef BERNIE_DRAW_FLAME_LIGHT_H
#define BERNIE_DRAW_FLAME_LIGHT_H

#include <SDL.h>

#include "render/lighting.h"

#define MAX_FLAME_EMBERS 6

typedef enum FlameSize {
    FLAME_LAMP,         /* a flame in a cage: reach 15 px */
    FLAME_TORCH,        /* a bare torch: reach 24 px */
    FLAME_SIZES
} FlameSize;

typedef struct FlameLight {
    int x;              /* the flame's middle, in screen pixels */
    int y;
    FlameSize size;     /* which of the two reaches: nothing it paints goes further from (x, y) than flame_light_reach() */
    float power;        /* 0..1.5: how hard it burns (flares when it casts, swells while charging) */
    float time;         /* seconds: the flicker, the twinkle and the embers */
    float seed;         /* so that two flames never flicker together */
    int floor_y;        /* the ground it lights, or a negative number for none (a flame in the air lights no floor); the pool is kept inside the reach */
    float bloom;        /* 0..1: how white-hot the heart is. A bare flame burns at 1; a flame behind glass and bars (a lamp) at about a third, or its cage is washed out */
    int embers;         /* how many sparks climb off it (0..MAX_FLAME_EMBERS) */
} FlameLight;

/* The reach in px of a size of flame: the radius of its outer layer, and the limit of all it paints. */
int flame_light_reach(FlameSize size);

/* The flicker of a flame as a multiplier near 1 (0.88..1.12): two sines that never line up. */
float flame_flicker(float time, float seed);

/* Under the thing that burns: the rim, the body and the pool on the floor. */
void flame_light_under(SDL_Renderer *renderer, const Lighting *lighting, const FlameLight *flame);

/* Over it: the white-gold heart, the cross of light, the twinkle and the rising embers. */
void flame_light_over(SDL_Renderer *renderer, const Lighting *lighting, const FlameLight *flame);

#endif /* BERNIE_DRAW_FLAME_LIGHT_H */
