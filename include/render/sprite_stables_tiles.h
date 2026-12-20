/*
 * sprite_stables_tiles.[ch] - Reindeer Stables' tiles: the barn's timber floor under a scatter of straw (and the dark timber under it), the hay-bale blocks (a bale on its side, bound with twine) and the
 * loft boards. Painted in the forest's own way (a dark outline, light from the upper right, a rim of light on the lit edge, three or more tones a material), in the stables' palette: hay gold, deep
 * barn red, weathered timber brown and lantern amber. (The snow of the yard and the paddock, the ladders and the gift boxes are the forest's own.)
 */
#ifndef BERNIE_SPRITE_STABLES_TILES_H
#define BERNIE_SPRITE_STABLES_TILES_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void stables_tiles_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_STABLES_TILES_H */
