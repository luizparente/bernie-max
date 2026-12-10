/*
 * sprite_lake_tiles.[ch] - Glimmer Lake's tiles: glassy blue ice (the floor and what is under it; the thin ice is the same ice, its cracks are
 *   draw_thin_cracks.c's), and the frozen rocks (crystal-faceted stone, snow-capped where it is open above).
 */
#ifndef BERNIE_SPRITE_LAKE_TILES_H
#define BERNIE_SPRITE_LAKE_TILES_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void lake_tiles_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_LAKE_TILES_H */
