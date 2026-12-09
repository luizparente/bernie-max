/*
 * sprite_cave_tiles.[ch] - The cave's rock: the floor's top, the deep rock under and beside it, and the roof
 *   with its stalactites. Brown and grey, with a few cracks that glow lava-orange (the renderer breathes a
 *   faint light into them, see draw_tiles.c).
 */
#ifndef BERNIE_SPRITE_CAVE_TILES_H
#define BERNIE_SPRITE_CAVE_TILES_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void cave_tiles_sprites_define(SpriteDef *defs);

/* Where the hot spark of crack `look` (0 .. CAVE_CRACK_LOOKS - 1) is, in its tile's pixels: its glow is centred on it. */
void cave_crack_hot(int look, int *x, int *y);

#endif /* BERNIE_SPRITE_CAVE_TILES_H */
