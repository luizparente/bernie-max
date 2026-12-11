/*
 * shape_tone.[ch] - How a creature painted from shapes (shape_canvas) is lit: the one light every one of them shares, warm from above, with cool indigo in
 * the shade (never grey or black), so the form reads in colour. The birds and the witch both take their tones from here.
 */
#ifndef BERNIE_SHAPE_TONE_H
#define BERNIE_SHAPE_TONE_H

#include <stdint.h>

/* A colour lit (toward cream) and in shade (toward indigo). */
uint32_t rgb_lift(uint32_t rgb);
uint32_t rgb_dim(uint32_t rgb);

/* A form's colour from the top of it (u = -1) to its underside (u = +1): a glint, lit, itself, shaded, deep in shadow. */
uint32_t tone(uint32_t base, float u);

#endif /* BERNIE_SHAPE_TONE_H */
