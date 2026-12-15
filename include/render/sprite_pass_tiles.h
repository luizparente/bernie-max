/*
 * sprite_pass_tiles.[ch] - Blizzard Pass's two tiles of its own: the ice wall (a climbable face of blue-white ice with notches for hands and boots, capped with snow at its top) and the
 *   dead-tree branch (a gnarled grey bough under a cap of snow, a one-way platform; the ground, rocks and ice of the pass are the forest's and the lake's, drawn by moonlight).
 */
#ifndef BERNIE_SPRITE_PASS_TILES_H
#define BERNIE_SPRITE_PASS_TILES_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void pass_tiles_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_PASS_TILES_H */
