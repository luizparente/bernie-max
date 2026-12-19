/*
 * sprite_mine_tiles.[ch] - Abandoned Mine's three tiles of its own: the scaffold board (weathered timber planks on a bracket, a one-way platform), the crumbling timber floor (rotten planks that fall about
 *   0.6 s after he steps on them) and the ore chest (an iron-banded chest set in a niche of gold-cracked rock, which his punch breaks open for coins). The rock, the blocks and the ladders of the mine are the cave's
 *   and the forest's, seen in the dark.
 */
#ifndef BERNIE_SPRITE_MINE_TILES_H
#define BERNIE_SPRITE_MINE_TILES_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void mine_tiles_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_MINE_TILES_H */
