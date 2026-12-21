/*
 * sprite_falls_ledge.[ch] - Arctic Falls' ice ledge: the one-way plank of frozen water (TILE_SHELF) that hangs at the foot of each wall of the climb and bridges the snow-bridge gaps of the rapids. A snow
 * cap over a slab of glazed ice with a fringe of icicles under it; three pieces (left end, stretch, right end). It had no picture of its own, so it was invisible: a platform he could stand on and not see.
 */
#ifndef BERNIE_SPRITE_FALLS_LEDGE_H
#define BERNIE_SPRITE_FALLS_LEDGE_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void falls_ledge_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_FALLS_LEDGE_H */
