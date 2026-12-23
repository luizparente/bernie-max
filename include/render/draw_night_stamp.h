/*
 * draw_night_stamp.[ch] - A painter of the sprite sheet's (a tree's, a snowman's part) put into the night scene pixel for pixel, sunk into the night air with the layer it stands on
 * (night_haze). The sleigh ride's town is painted into one layer, so the sheet's textures cannot be used there; the painters can, and what stands in the town is then the forest's own.
 */
#ifndef BERNIE_DRAW_NIGHT_STAMP_H
#define BERNIE_DRAW_NIGHT_STAMP_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "render/sprite_art.h"

#define NIGHT_STAMP_W 56
#define NIGHT_STAMP_H 80

typedef struct NightStamp {
    int w, h;                                       /* 0 x 0 until it has been painted */
    uint32_t px[NIGHT_STAMP_H][NIGHT_STAMP_W];      /* 0xAARRGGBB; alpha 0 is nothing */
} NightStamp;

/* Paints `paint(arg)` once, `w` by `h`. True when the stamp holds a picture (now or from before); false when it is too big or there is no surface to paint on. */
bool night_stamp_paint(NightStamp *stamp, PaintFn paint, int arg, int w, int h);

/* The picture with its top-left at (x, y), mirrored if `flip`. */
void night_stamp_draw(SDL_Renderer *renderer, const NightStamp *stamp, int x, int y, bool flip, int haze);

/* Is there ink at (x, y) of the picture? */
bool night_stamp_inked(const NightStamp *stamp, int x, int y);

#endif /* BERNIE_DRAW_NIGHT_STAMP_H */
