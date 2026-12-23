/*
 * draw_moon.[ch] - A great full moon, pixel by pixel: a shaded disc with its grey seas, craters lit from the upper left, one of them throwing bright rays, and a soft glow round it that fades
 * away with distance. The Cold Cemetery's is pale and cold, the sleigh ride's warm ivory: the same painter, two tunings (the user, 2026-12-22: "the moon also looks very boring and can be MUCH improved").
 */
#ifndef BERNIE_DRAW_MOON_H
#define BERNIE_DRAW_MOON_H

#include <SDL.h>
#include <stdint.h>

typedef struct MoonLook {
    uint32_t disc[4];       /* brightest first */
    uint32_t sea[2];        /* the grey seas, lit and shaded */
    uint32_t glow;          /* the light it sheds on the sky about it */
} MoonLook;

extern const MoonLook k_moon_cold, k_moon_warm;

/* Its middle at (cx, cy). */
void draw_moon(SDL_Renderer *renderer, int cx, int cy, int radius, const MoonLook *look);

#endif /* BERNIE_DRAW_MOON_H */
