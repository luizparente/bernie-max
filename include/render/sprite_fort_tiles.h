/*
 * sprite_fort_tiles.[ch] - The Snow Fort's tiles: packed snow-brick under a cap of snow (the walkway) and bare (the wall inside), the ice-glazed rampart, ice-block masonry with a crenellated cap,
 * the cracked snow-brick wall only the Holly Shield breaks, the iron-and-ice portcullis, the plank of a drawbridge or a balcony, and the crumbling ledge. Painted in the forest's own way (a dark outline
 * colour, light from the upper right, a lit edge, three or more tones a material, cool violet shadows) in the fort's palette: ice blue, snow white and steel grey under a twilight of violet and rose.
 */
#ifndef BERNIE_SPRITE_FORT_TILES_H
#define BERNIE_SPRITE_FORT_TILES_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void fort_tiles_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_FORT_TILES_H */
