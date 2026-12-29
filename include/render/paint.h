/*
 * paint.h - Helpers for painting pixel art onto SDL surfaces.
 *
 * Everything the game draws is built from whole pixels. Where a smooth
 * gradient or glow is wanted, it is quantised to a few levels and ordered-
 * dithered with a Bayer matrix, the way 8/16-bit hardware did it, so soft
 * effects keep the crisp pixel-art look instead of turning into a blur.
 */
#ifndef BERNIE_PAINT_H
#define BERNIE_PAINT_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

/* A new fully transparent RGBA surface, or NULL (after printing why). */
SDL_Surface *paint_surface(int w, int h);

/* Wraps a surface in a texture and frees the surface. NULL on failure. */
SDL_Texture *paint_texture(SDL_Renderer *renderer, SDL_Surface *surface);

/* The same, but the surface stays the caller's. */
SDL_Texture *paint_texture_keep(SDL_Renderer *renderer, SDL_Surface *surface);

/* Writes one pixel (replacing what was there); outside the surface is ignored. */
void paint_put(SDL_Surface *s, int x, int y, uint32_t rgb, int alpha);

/* Reads one pixel; false (and untouched outputs) outside the surface. */
bool paint_get(const SDL_Surface *s, int x, int y, uint32_t *rgb, int *alpha);

void paint_rect(SDL_Surface *s, int x, int y, int w, int h, uint32_t rgb,
                int alpha);

/* Linear blend of two 0xRRGGBB colours: `t` 0 gives `a`, 256 gives `b`. */
uint32_t rgb_mix(uint32_t a, uint32_t b, int t);

/* Splits / joins a colour's channels. */
static inline int rgb_r(uint32_t rgb) { return (int)((rgb >> 16) & 0xffu); }
static inline int rgb_g(uint32_t rgb) { return (int)((rgb >> 8) & 0xffu); }
static inline int rgb_b(uint32_t rgb) { return (int)(rgb & 0xffu); }

/*
 * Ordered-dither threshold for a pixel, 0..15 (a 4x4 Bayer matrix). A level
 * with fraction f in [0,1] rounds up where bayer4(x, y) < f * 16.
 */
int bayer4(int x, int y);

/* Rounds `value` (in level units, e.g. 2.4) to a whole level with dithering. */
int dither_level(float value, int x, int y);

/*
 * Like dither_level(), but the rounding only blends over the middle `width`
 * (0..1) of each step and is flat elsewhere: broad solid bands with a short
 * dithered seam between them, instead of dither all over.
 */
int dither_banded(float value, int x, int y, float width);

/*
 * Outlines what is painted in `r` (the cell must have a transparent margin of a pixel all round
 * for the outline to land in): every empty pixel touching a painted one, not diagonally, takes
 * the average of what it touches mixed with `ink` (`strength` 0..256 of it), so a prop is
 * drawn round in a dark shade of its own colours instead of one flat black.
 */
void paint_outline(SDL_Surface *s, SDL_Rect r, uint32_t ink, int strength);

/* Deterministic 0..2^32-1 hash of a pixel / tile position and a salt. */
uint32_t hash2(int x, int y, uint32_t salt);

#endif /* BERNIE_PAINT_H */
