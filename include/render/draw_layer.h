/*
 * draw_layer.[ch] - A sheet of pixels in memory for the scenes that paint the whole screen dot by dot (the finale's night skies): while one is open, fill_square() and fill_row()
 * (draw_util.h) land in it, and it goes to the screen in one piece. A draw call a pixel costs a fiftieth of a second a frame; this costs next to nothing.
 */
#ifndef BERNIE_DRAW_LAYER_H
#define BERNIE_DRAW_LAYER_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#define DRAW_LAYER_MAX_W 1920       /* a screen wider than this is painted directly */

/* Opens a sheet `width` wide and the screen's height, all clear. */
void draw_layer_begin(int width);

bool draw_layer_active(void);

/* A solid block on the open sheet; what falls outside it is dropped. */
void draw_layer_fill(uint32_t rgb, int x, int y, int w, int h);

/* Adds light to one pixel: `alpha` 0..255 of `rgb`. With no sheet open it goes straight to the screen. */
void draw_layer_add(SDL_Renderer *renderer, int x, int y, uint32_t rgb, int alpha);

/* Lays `alpha` 0..255 of `rgb` over one pixel of a sheet that holds nothing else (the dark's veil). With no sheet open it goes straight to the screen. */
void draw_layer_veil(SDL_Renderer *renderer, int x, int y, uint32_t rgb, int alpha);

/* Puts the sheet on the screen and closes it. */
void draw_layer_end(SDL_Renderer *renderer);

#endif /* BERNIE_DRAW_LAYER_H */
