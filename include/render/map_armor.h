/*
 * map_armor.[ch] - The knight armor (sprite_armor.h) on the world map's little Bernie (map_bernie.h): too small for plates of its own, so
 * his clothes, his boots and his hands turn to steel where they are. Painted before the scarf is dyed and the helmet put on (map_hat.h).
 */
#ifndef BERNIE_MAP_ARMOR_H
#define BERNIE_MAP_ARMOR_H

#include "render/map_bernie.h"

/* On the frame whose corner is at (x, y). */
void mini_armor_paint(SDL_Surface *surface, int x, int y, MiniFrame frame);

#endif /* BERNIE_MAP_ARMOR_H */
