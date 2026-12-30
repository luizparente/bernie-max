/*
 * sprite_bernie.[ch] - Bernie's hand-drawn frames: head, eyes, mouths, torsos,
 *   arms, legs, climbing, ducking and the somersault ball, and the table that
 *   stacks them into one sprite per pose.
 */
#ifndef BERNIE_SPRITE_BERNIE_H
#define BERNIE_SPRITE_BERNIE_H

#include "render/sprite_art.h"
#include "render/sprite_seated.h"

/* Puts this thing's sprites into the table of definitions. */
void bernie_sprites_define(SpriteDef *defs);

/* What `bitmap` is in armor (sprite_armor.h): its plate twin (a pixel to the left: `dx`), itself for a head or a snowball, NULL when armor_plate() makes it. */
const Bitmap *bernie_armored(const Bitmap *bitmap, int *dx);

/* Bernie sitting on the sledge, facing right, upright, as a grid of glyphs (sprite_seated.h): his own bitmaps in new places; in plate if `armored`. */
void bernie_seated_grid(SeatedGrid grid, SeatedLook look, SeatedPart part, bool armored);

#endif /* BERNIE_SPRITE_BERNIE_H */
