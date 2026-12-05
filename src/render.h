/*
 * render.h - Draws a Game onto an SDL renderer at logical resolution.
 */
#ifndef BERNIE_RENDER_H
#define BERNIE_RENDER_H

#include <SDL.h>
#include <stdbool.h>

#include "game.h"
#include "sprites.h"

/*
 * Clears and draws one complete frame (without presenting it). With
 * `debug_overlay`, hitboxes and the tile grid are drawn on top.
 */
void render_game(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const Game *game, bool debug_overlay);

#endif /* BERNIE_RENDER_H */
