/*
 * clock_art.[ch] - The shared helper of the Clocktower's composed art. A frame is a few layers, back to front, each a ShapeArt cropped to its own pixels and placed on the frame's card;
 * the shape canvas inks a line wherever a layer passes over the one behind, which is what keeps a wing apart from a bell and a bell from a back. The same frame goes into the canvas
 * (a creature: inked, rim-lit, frozen, tumbled) or is drawn on its own (a prop). One place for it, so no painter keeps its own copy.
 */
#ifndef BERNIE_CLOCK_ART_H
#define BERNIE_CLOCK_ART_H

#include <SDL.h>

#include "render/shape_art.h"

#define CLOCK_INK 0x1c0e0a          /* the outline of everything in the tower: a dark brown, not black */
#define CLOCK_RIM 46                /* how much the top edges catch the light */

typedef struct ClockLayer {
    ShapeArt art;
    int x, y;                       /* the layer's top left on the frame's card */
} ClockLayer;

typedef struct ClockFrame {
    const ClockLayer *layers;       /* back to front */
    int count;
    int joint_x, joint_y, joint_r;  /* where the front layer (a wing) joins what is behind: no ink within joint_r of it (0: no joint) */
} ClockFrame;

/*
 * Puts `frame` into the shape canvas (shape_begin was called). The card's column `mid` is the thing's middle and its row `up` (just under the last row) is the feet, which are `mid_up` px
 * below the box's middle; `dir` (+1 / -1) mirrors it.
 */
void clock_art_stamp(const ClockFrame *frame, const WreckKey *keys, int mid, int up, int mid_up, int dir);

/* Draws a still thing on its own: the card's column `mid` at screen x `sx`, the bottom of row `up - 1` standing on screen row `floor_y - 1` (the outline reaches floor_y). */
void clock_art_draw(SDL_Renderer *renderer, const ClockFrame *frame, const WreckKey *keys, int mid, int up, int sx, int floor_y);

#endif /* BERNIE_CLOCK_ART_H */
