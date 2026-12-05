/*
 * render.h - Draws a Game onto an SDL renderer at logical resolution.
 */
#ifndef BERNIE_RENDER_H
#define BERNIE_RENDER_H

#include <SDL.h>
#include <stdbool.h>

#include "fx.h"
#include "game.h"
#include "sprites.h"

/*
 * Clears and draws one complete frame (without presenting it): the backdrop,
 * the world and its characters, the visual effects in `fx`, and the lighting
 * on top. With `debug_overlay`, hitboxes and the tile grid are drawn last.
 *
 * Only the effects' own state animates with time; the game is read, never
 * changed.
 */
void render_game(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const Game *game, const Fx *fx, bool debug_overlay);

#endif /* BERNIE_RENDER_H */
