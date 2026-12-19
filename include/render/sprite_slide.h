/*
 * sprite_slide.[ch] - What is in the way on Glacier Slide, painted into the atlas from shapes: stones (a warm grey, half under the snow), rocks (dark,
 * faceted, cracked, in four sizes), blue ice blocks (glass with a bright edge and a cracked heart) and the booby-trapped snowmen (the forest's
 * snowman's colours: three balls, coal eyes and a coal grin, a carrot, a scarf, and sometimes a top hat or the red cap of the Baron's army).
 *
 * The same pipeline as every sprite here (the forest's palette, one dark selective outline round each, light from the upper right: `part_tone`), but
 * each is drawn with its own cell and margin so it needs no polish. The painters share `part_shapes` with the birds and the toy soldiers.
 */
#ifndef BERNIE_SPRITE_SLIDE_H
#define BERNIE_SPRITE_SLIDE_H

#include "render/sprite_art.h"

#define SLIDE_STONE_W 20
#define SLIDE_STONE_H 10
#define SLIDE_ROCK_W 56             /* the widest fused boulder (about 2.1 x 24 px) plus its outline and a margin: the old 38 cut the big ones off at the sides */
#define SLIDE_ROCK_H 32
#define SLIDE_ROCK_BODY_W 38        /* the width the ground line under a rock is read at (what the cell was before the margin grew) */
#define SLIDE_ICE_W 20
#define SLIDE_ICE_H 19
#define SLIDE_SNOWMAN_W 26
#define SLIDE_SNOWMAN_H 38

/* How far up from the sprite's last row the ground line is (the margin where the outline lands): the sprites stand `SLIDE_FOOT` rows above their bottom. */
#define SLIDE_FOOT 1

void slide_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_SLIDE_H */
