/*
 * frost.[ch] - What a creature looks like when the Icy Sword has frozen it: the creature itself goes ice (not a block of ice round it:
 *   the user, 2026-12-10, "I want the enemy itself to go frozen"). Its own pixels turn light blue, keeping its shading (the dark parts
 *   a deeper blue, the light parts white, the dark outline a deep blue line so the shape still reads), with white snow settled on it, a glossy
 *   sheen in slanting streaks and a gleam that sweeps across now and then.
 *
 * It is a colour filter: `frost_colour` maps one colour at one pixel. The creatures painted pixel by pixel get it through draw_util's
 * fill_square while a frost is begun (frost_begin .. frost_end around the painter); the ones that are sprites in the atlas
 * (the penguins) have a frozen twin baked with it (sprite_frozen_penguin.h). The pattern is anchored to the creature, not the screen, so
 * it does not crawl when the camera moves. Dithered in the thaw: as `strength` falls the pixels give their colour back one by one.
 */
#ifndef BERNIE_FROST_H
#define BERNIE_FROST_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * The frozen look of colour `rgb` at pixel (x, y) of a creature (x, y counted from its corner, so the pattern stays on it). `gleam`
 * is where the sweeping highlight is, in pixels along the diagonal, or < 0 for none.
 */
uint32_t frost_colour(uint32_t rgb, int x, int y, int gleam);

/* From here to frost_end, draw_util's fill_square and fill_row paint through the filter; (anchor_x, anchor_y) is the creature's corner. */
void frost_begin(int anchor_x, int anchor_y, float strength, float time);
void frost_end(void);

/* Is a frost begun? And `rgb` at screen pixel (x, y) as it should be painted now (call it only while one is begun). */
bool frost_active(void);
uint32_t frost_apply(uint32_t rgb, int x, int y);

/* Bakes the frozen look into every painted pixel of `rect` in `s` (the penguins' frozen twins in the atlas); transparent pixels stay so. */
void frost_surface(SDL_Surface *s, SDL_Rect rect);

#endif /* BERNIE_FROST_H */
