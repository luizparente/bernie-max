/*
 * render_wardrobe.[ch] - Draws the wardrobe (ui/wardrobe.h): in each square Bernie himself, as he is in the game, in that
 * garment and the rest of what he wears. The one he has on has a gold edge and a tick (draw_squares.h);
 * a costume is in greys until the game is `beaten`.
 */
#ifndef BERNIE_RENDER_WARDROBE_H
#define BERNIE_RENDER_WARDROBE_H

#include <SDL.h>

#include "render/sprites.h"
#include "ui/wardrobe.h"

/* `time` is seconds since it was opened. */
void render_wardrobe(SDL_Renderer *renderer, const SpriteSheet *sheet, const SquareCursor *cursor,
                     const Outfit *outfit, bool beaten, float time);

/* Him in a square with its top left at (x, y), in garment `index` of `piece` and the rest of `outfit`, his scarf stirring behind him. */
void draw_wardrobe_model(SDL_Renderer *renderer, const SpriteSheet *sheet, const Outfit *outfit, int piece, int index, int x, int y, float time);

#endif /* BERNIE_RENDER_WARDROBE_H */
