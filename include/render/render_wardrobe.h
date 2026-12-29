/*
 * render_wardrobe.[ch] - Draws the wardrobe (ui/wardrobe.h): a panel with a window on the squares, and in
 * each square Bernie himself, as he is in the game, in that garment and the rest of what he wears.
 * The one he has on has a gold edge and a tick, the cursor is a bright frame that breathes, and a bar at
 * the side shows how far down the list the window is.
 */
#ifndef BERNIE_RENDER_WARDROBE_H
#define BERNIE_RENDER_WARDROBE_H

#include <SDL.h>

#include "render/sprites.h"
#include "ui/wardrobe.h"

/* `time` is seconds since it was opened. */
void render_wardrobe(SDL_Renderer *renderer, const SpriteSheet *sheet, const Wardrobe *wardrobe,
                     const Outfit *outfit, float time);

#endif /* BERNIE_RENDER_WARDROBE_H */
