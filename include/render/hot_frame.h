/*
 * hot_frame.[ch] - One cropped frame of a Hot Springs creature's hand-shaded art, and how it is put in the shape canvas. The frames are generated (tools/hotsprings_art/emit.py) and each
 * is cut to its own pixels, so it carries where its left column and its top row go.
 */
#ifndef BERNIE_HOT_FRAME_H
#define BERNIE_HOT_FRAME_H

#include "render/shape_art.h"

typedef struct HotFrame {
    ShapeArt art;
    int x0;             /* px right of the creature's middle, of the art's left column */
    int up;             /* px above its feet, of the art's top row's upper edge */
} HotFrame;

/* A small picture of rows (props, the fan, the captives): `ax`, `ay` is the pixel of it that is put on the point asked for. */
typedef struct HotArt {
    const char *const *rows;
    int width;
    int height;
    int ax;
    int ay;
} HotArt;

/* Draws `art` with its anchor on screen pixel (x, y), mirrored about the anchor when `flip`, with a one-pixel line of `ink` round it. */
void hot_art_draw(SDL_Renderer *renderer, const HotArt *art, const WreckKey *keys, int x, int y, bool flip, uint32_t ink);

/* Stamps `frame` into the shape canvas (shape_begin was called), moved by (dx, dy) px; `mid_up` is how far above the feet the canvas's middle is. */
void hot_frame_stamp(const HotFrame *frame, const WreckKey *keys, int mid_up, int dx, int dy);

#endif /* BERNIE_HOT_FRAME_H */
