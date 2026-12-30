/*
 * render_options.[ch] - Draws the options menu (ui/options.h) over the start menu or a paused game: what
 * is behind it dimmed, and a panel with the page that is open, its list here, the wardrobe in
 * render_wardrobe.c and the items in render_items.c.
 */
#ifndef BERNIE_RENDER_OPTIONS_H
#define BERNIE_RENDER_OPTIONS_H

#include <SDL.h>

#include "render/sprites.h"
#include "ui/options.h"

/* Draws the page that is open. */
void render_options(SDL_Renderer *renderer, const SpriteSheet *sheet, const OptionsMenu *options);

#endif /* BERNIE_RENDER_OPTIONS_H */
