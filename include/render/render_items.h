/*
 * render_items.[ch] - Draws the items page (ui/items_page.h): the wardrobe's squares (draw_squares.h) with an item in each,
 * the one in his hand edged in gold with a tick, those he has not found in greys, and over them the name of the one under
 * the cursor. The first square is Bernie himself with nothing in his hand.
 */
#ifndef BERNIE_RENDER_ITEMS_H
#define BERNIE_RENDER_ITEMS_H

#include <SDL.h>

#include "render/sprites.h"
#include "ui/items_page.h"

/* `time` is seconds since it was opened; `outfit` is what he wears. */
void render_items(SDL_Renderer *renderer, const SpriteSheet *sheet, const SquareCursor *cursor,
                  const ItemBag *bag, const Outfit *outfit, float time);

#endif /* BERNIE_RENDER_ITEMS_H */
