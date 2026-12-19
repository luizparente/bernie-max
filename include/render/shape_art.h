/*
 * shape_art.[ch] - Hand-pixelled art stamped into the shape canvas: a picture is rows of characters (as wreck_art.h's), but it is put in the canvas pixel by pixel with a depth and a group, so the
 * creature is inked, rim-lit, frozen and tumbled like every other one painted through shape_canvas. It is how the Icebound Wreck's creatures get far more detail than shapes can.
 */
#ifndef BERNIE_SHAPE_ART_H
#define BERNIE_SHAPE_ART_H

#include "render/wreck_art.h"

#define SHAPE_ART_NO_CLIP 1000      /* a clip so low that nothing is clipped */

typedef struct ShapeArt {
    const char *const *rows;
    int width;
    int height;
} ShapeArt;

/*
 * Stamps `art` into the shape canvas (shape_begin was called). The creature is described facing ahead (+x): column 0 of the art is at `x0` px ahead of the middle, its top row's upper edge is at
 * `up_top` px above the feet, and the box's middle is `mid_up` px above the feet; `dir` (+1 / -1) mirrors it. `lean` bends it: each row moves sideways by lean * its height above the feet / 20
 * (rounded), a creature reeling from a blow. Call back to front: a later stamp covers an earlier one.
 */
void shape_art_stamp(const ShapeArt *art, const WreckKey *keys, int mid_up, int dir, int x0, int up_top, float lean, int depth, int group);

/* The same, but only the pixels at least `clip_up` px above the feet are put in: a creature climbing out of the floor (clip_up 0) shows only what is over it. */
void shape_art_stamp_above(const ShapeArt *art, const WreckKey *keys, int mid_up, int dir, int x0, int up_top, float lean, int depth, int group, int clip_up);

/* One pixel of `colour` at (x ahead, up) in the same frame (a spark, a puff of smoke), in front. */
void shape_art_dot(int mid_up, int dir, int x, int up, int colour, int depth, int group);

#endif /* BERNIE_SHAPE_ART_H */
