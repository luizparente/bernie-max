/*
 * sprite_tree.[ch] - The pine trees, painted for each size and look from
 *   proportions.
 */
#ifndef BERNIE_SPRITE_TREE_H
#define BERNIE_SPRITE_TREE_H

#include <SDL.h>
#include <stdbool.h>

#include "render/sprite_art.h"

/*
 * Paints one pine of size step `size` and snow pattern `look` onto `s` with its top-left corner at (ox, oy): the very tree the sprite
 * sheet holds, so the lake's pines in the distance are the forest's pines. `snowy` lays on more snow (thicker along every bough, more
 * clumps): the same tree after a heavier fall. (The sprite sheet's trees are never snowy: the forest's stay as they were.)
 */
void tree_paint(SDL_Surface *s, int ox, int oy, int size, int look, bool snowy);

/* Puts this thing's sprites into the table of definitions. */
void tree_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_TREE_H */
