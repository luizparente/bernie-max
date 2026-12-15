/*
 * skeleton_heap.[ch] - The heap of bones a struck skeleton falls into (see skeleton_heap.h).
 */
#include "render/skeleton_heap.h"

#include <math.h>

#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/skeleton_parts.h"

/* A heap of bones: a mound of ribs and long bones with a skull on top (a second one half buried), femurs sticking out, dark gaps between. */
static int heap_at(float x, float up, float shrink, int *depth, int *group)
{
    *depth = 0;
    *group = 30;
    const float h = 8.0f * shrink;
    if (up < 0.0f || up > h + 5.0f) {
        return SHAPE_NO_COLOUR;
    }
    if (part_in_ellipse(x, up, 1.6f, h + 0.4f, 3.6f, 3.4f)) {                          /* the skull on top */
        if (part_in_ellipse(x, up, 2.9f, h + 0.7f, 1.3f, 1.3f)) {
            return SOCKET;
        }
        if (up < h - 1.6f + 0.4f && x > 2.6f) {
            return BONE_DARK;                                                           /* its jaw, hanging */
        }
        return up > h + 1.6f ? BONE_LIT : (x < -0.4f ? BONE_SHADE : BONE);
    }
    if (part_in_ellipse(x, up, -5.2f, 2.0f, 2.3f, 2.0f)) {                              /* a second skull, half buried */
        return part_in_ellipse(x, up, -4.4f, 2.3f, 0.8f, 0.8f) ? (int)SOCKET : (up > 3.0f ? (int)BONE : (int)BONE_SHADE);
    }
    if (part_near_stroke(x, up, -8.0f, 1.0f, 3.0f, h + 3.0f, 0.75f)) {                  /* a thigh bone leaning on it */
        return up > h ? BONE_LIT : BONE_SHADE;
    }
    if (part_near_stroke(x, up, 9.0f, 0.8f, -1.0f, h + 1.8f, 0.7f)) {
        return BONE;
    }
    if (part_near_stroke(x, up, 6.5f, 1.2f, 7.8f, h + 3.2f, 0.55f)) {                  /* a rib curving out */
        return BONE_LIT;
    }
    if (part_in_ellipse(x, up, 0.0f, 0.6f, 9.4f, h - 0.4f)) {
        const int cell = ((int)floorf((x + 10.0f) * 1.3f) * 7 + (int)floorf(up * 1.6f) * 3) % 5;
        if (cell == 0) {
            return BONE_GAP;                                                            /* a gap between the bones */
        }
        return cell == 1 ? BONE_LIT : (cell == 2 ? BONE_SHADE : (up < 2.2f ? BONE_DARK : BONE));
    }
    return SHAPE_NO_COLOUR;
}


bool skeleton_heap_pixel(float x, float up, float rise, int *colour, int *depth, int *group, float *sink)
{
    *colour = SHAPE_NO_COLOUR;
    *sink = (1.0f - rise) * 20.0f;
    if (rise >= 1.0f) {
        return false;
    }
    const int heap = heap_at(x, up, 1.0f - rise * 0.5f, depth, group);
    if (heap != SHAPE_NO_COLOUR && rise < 0.85f) {
        *colour = heap;
        return true;
    }
    return up < 8.0f * (1.0f - rise);                                                    /* still under the bones: nothing; else the figure, sunk */
}
