/*
 * item_icons.[ch] - The picture of each item for the ITEMS page (render_items.h): what is seen in Bernie's hand in the
 *   game, painted by the very painters that put it there (draw_held_things.h, draw_held_cane.h), without him, in the middle
 *   of its square (the fan alone is shown open, not folded as he carries it); and the same in greys, for one he has not found yet. After them,
 *   him in each costume, for the greys the wardrobe shows until the game is beaten (render_wardrobe.h).
 *
 * They are painted once, at start-up, on a texture of two rows: the colours above, the greys below.
 */
#ifndef BERNIE_ITEM_ICONS_H
#define BERNIE_ITEM_ICONS_H

#include "items/stage_item.h"
#include "render/sprites.h"

/* Paints them (`sheet` has all its other pictures by now). NULL when it cannot be done: the caller destroys what it gets. */
SDL_Texture *item_icons_create(SDL_Renderer *renderer, const SpriteSheet *sheet);

/* Draws the square of `item` with its top left at (x, y): its room and the item in it, in greys unless `found`. */
void draw_item_icon(SDL_Renderer *renderer, const SpriteSheet *sheet, StageItem item, bool found, int x, int y);

/* The same, in greys, of him in a costume that is not his to wear yet. */
void draw_locked_costume(SDL_Renderer *renderer, const SpriteSheet *sheet, int costume, int x, int y);

#endif /* BERNIE_ITEM_ICONS_H */
