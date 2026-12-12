/*
 * sprite_workshop_tiles.[ch] - The Elf Workshop's tiles, painted like the forest's (a dark outline, five tones from the lit upper right to the shade, a rim of
 *   light, dithering where tones meet) in the toy factory's materials: worn wooden planks edged with iron for the floor, painted toy-block crates for the
 *   blocks, wrapped gift boxes for the presents, an iron grating for the one-way catwalks, a brass pipe ladder, and riveted boiler plate for the roof.
 *   (The conveyor belts are animated, so they are drawn by draw_belts.c, not here.)
 */
#ifndef BERNIE_SPRITE_WORKSHOP_TILES_H
#define BERNIE_SPRITE_WORKSHOP_TILES_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void workshop_tiles_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_WORKSHOP_TILES_H */
