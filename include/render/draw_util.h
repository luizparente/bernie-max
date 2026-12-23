/*
 * draw_util.[ch] - Small drawing helpers every draw_*.c shares: world-to-pixel
 *   rounding, one sprite, filled squares and rows, a dot, a fade ramp, and
 *   lifting a character onto the thing it stands on.
 */
#ifndef BERNIE_DRAW_UTIL_H
#define BERNIE_DRAW_UTIL_H

#include "render/sprites.h"

/* Rounds a world coordinate to the nearest screen pixel. */
int to_pixel(float value);

/*
 * The camera scrolls the world sideways: `origin_x` is the screen x of the
 * map's left edge, i.e. minus the camera's whole-pixel position (positive when
 * a map narrower than the screen sits centred). Everything below draws in world
 * coordinates plus origin_x.
 */
/* One sprite turned `degrees` counter-clockwise about its own middle (nearest-neighbour, nothing smoothed): its top left corner is where the unturned one would be. */
void draw_sprite_turned(SDL_Renderer *renderer, const SpriteSheet *sheet, SpriteId id, int x, int y, float degrees);

void draw_sprite(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 SpriteId id, int x, int y, bool flip);

/*
 * Whoever stands on a floating present rides it as it hovers and sinks:
 * everything drawn between lift_begin() and lift_end() is shifted down by
 * `dy` pixels (whole ones: the pixels stay square).
 */
void lift_begin(SDL_Renderer *renderer, int dy, int view_w);

void lift_end(SDL_Renderer *renderer, int dy);

/* A horizontal run of pixels in one colour. */
void fill_row(SDL_Renderer *renderer, int x, int y, int w, uint32_t rgb);

void fill_square(SDL_Renderer *renderer, uint32_t colour, int x, int y,
                 int size);

/* Fading in whole steps, not smoothly: four levels is plenty at this size. */
/* One pixel of which only `alpha` of 255 covers what is there (frost and tumbling as fill_square has them). */
void blend_pixel(SDL_Renderer *renderer, uint32_t colour, int alpha, int x, int y);

int fade_alpha(float progress, int max_alpha);

void put_dot(SDL_Renderer *renderer, int x, int y, int w);

#endif /* BERNIE_DRAW_UTIL_H */
