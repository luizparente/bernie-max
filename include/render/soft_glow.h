/*
 * soft_glow.[ch] - THE glow of the game: every sun, moon, flame, lamp, window and magic light is this one (the user, 2026-12-23, of the Cold Cemetery's moon: "that's the correct way to do
 * it ... apply the same effect to all of them"). Light added to what is behind it, strongest at the edge of the thing that shines and dying away along one smooth curve to nothing, with no
 * band, ring or speckle anywhere: it is quantised in steps of SOFT_GLOW_STEP of 255, too close to tell apart, and dithered between them. Never paint a halo any other way.
 */
#ifndef BERNIE_SOFT_GLOW_H
#define BERNIE_SOFT_GLOW_H

#include <SDL.h>
#include <stdint.h>

#define SOFT_GLOW_STEP 4
#define SOFT_GLOW_PEAK 84.0f        /* of 255: what a moon sheds at its edge */
#define SOFT_GLOW_SPREAD 1.6f       /* how far beyond its edge a sun's or moon's light reaches, in its radii... */
#define SOFT_GLOW_ORB_REACH 40.0f   /* ...and never less than this many px, so that a small one glows too */

/* The alpha (0..255) at (x, y) of light that is `left` of its way from gone (0) to full (1), `peak` when full. */
int soft_glow_alpha(float left, float peak, int x, int y);

/* `under` with `alpha` of the light `rgb` added. */
uint32_t soft_glow_add_rgb(uint32_t under, uint32_t rgb, int alpha);

/* The light of a sun or moon of radius `radius` at (cx, cy) on a surface: on its face and round it. Call it after the disc is painted. */
void soft_glow_orb(SDL_Surface *s, int cx, int cy, int radius, uint32_t rgb);

/* The light of everything lit that was painted on a surface (windows, panes, flames): every pixel of one of the `count` colours `lit` sheds it, `reach` px round, never over itself. Call it once,
 * after the painting. It goes round the sides, as a backdrop strip does; rows below the screen's height are not looked at, so it is not for the sprite sheet. Where nothing is painted it leaves a translucent veil. */
void soft_glow_lit(SDL_Surface *s, const uint32_t *lit, int count, int reach, uint32_t rgb, float peak);

/* The light round a lit box drawn on the screen (never inside it), gone `reach` px from it: added to the screen, or to the open layer (draw_layer.h). */
void soft_glow_draw(SDL_Renderer *renderer, SDL_Rect lit, int reach, uint32_t rgb, float peak);

#endif /* BERNIE_SOFT_GLOW_H */
