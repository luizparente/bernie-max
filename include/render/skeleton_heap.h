/*
 * skeleton_heap.[ch] - The heap of bones a Bone Wanderer lies as before it rises (a wanderer that is placed as a pile), and gets up out of. (A skeleton that is STRUCK does not use it: it
 * breaks into pieces, skeleton_break.h.) The painter asks it first for every pixel: if the pixel is the heap's (or is still hidden under the bones) it answers, else it says how far to sink
 * the standing figure. Render-only.
 */
#ifndef BERNIE_SKELETON_HEAP_H
#define BERNIE_SKELETON_HEAP_H

#include <stdbool.h>

/* The pixel at (`x`, `up`) of a skeleton `rise` (0 a heap .. 1 whole) of the way up. True when it is the heap's:
 * `colour` is then the answer (SHAPE_NO_COLOUR for none). False when the standing figure paints it, its pixels moved down by `sink` px. `depth`/`group` are for shape_set. */
bool skeleton_heap_pixel(float x, float up, float rise, int *colour, int *depth, int *group, float *sink);

#endif /* BERNIE_SKELETON_HEAP_H */
