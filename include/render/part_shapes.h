/*
 * part_shapes.[ch] - The tests every creature painted per pixel from parts (the toy soldiers, the jack-in-the-box, the locomotive) is built from: is a point
 *   (x to the right of the creature's middle, `up` from its feet, both in the picture's pixels) inside a box, an ellipse or near a stroke, and how a form
 *   is lit across it (the one light every creature shares: from the upper right, see shape_tone.h). Parts are tested front to back; the first hit is the colour.
 */
#ifndef BERNIE_PART_SHAPES_H
#define BERNIE_PART_SHAPES_H

#include <stdbool.h>
#include <stdint.h>

/* Inside the box from (x0, up0) to (x1, up1), edges included. */
bool part_in_rect(float x, float up, float x0, float up0, float x1, float up1);

/* Inside the ellipse with middle (cx, cy) and radii (rx, ry). */
bool part_in_ellipse(float x, float up, float cx, float cy, float rx, float ry);

/* Within `half` of the stroke from (ax, ay) to (bx, by). */
bool part_near_stroke(float x, float up, float ax, float ay, float bx, float by, float half);

/* `base` lit as the point (x, up) of a form centred on (cx, cy) with radii (rx, ry): bright toward the top and the right, indigo-shaded toward the bottom and left. */
uint32_t part_tone(uint32_t base, float x, float up, float cx, float cy, float rx, float ry);

/* The same, for a box (its middle and half sizes). */
uint32_t part_tone_rect(uint32_t base, float x, float up, float x0, float up0, float x1, float up1);

/* The same, for a creature that may face left: its frame is mirrored about the form's middle (cx) when `dir` is -1, so the light stays on the upper right of the SCREEN whichever way it faces. */
uint32_t part_tone_facing(uint32_t base, float x, float up, float cx, float cy, float rx, float ry, int dir);
uint32_t part_tone_rect_facing(uint32_t base, float x, float up, float x0, float up0, float x1, float up1, int dir);

#endif /* BERNIE_PART_SHAPES_H */
