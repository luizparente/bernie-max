/*
 * draw_night_cloud.[ch] - A night cloud: a ragged, wind-torn bank whose top catches the moon (silver-edged near it), its underside in shadow and its edges
 * breaking up into dither (the user, 2026-12-22: "the clouds in the final battle stage look like big stains").
 */
#ifndef BERNIE_DRAW_NIGHT_CLOUD_H
#define BERNIE_DRAW_NIGHT_CLOUD_H

#include <SDL.h>
#include <stdint.h>

/* The bank's flat underside is centred at (x, base); it is `width` across; `seed` shapes it; (moon_x, moon_y) is where its light comes from. */
void draw_night_cloud(SDL_Renderer *renderer, int x, int base, int width, uint32_t seed, int moon_x, int moon_y);

#endif /* BERNIE_DRAW_NIGHT_CLOUD_H */
