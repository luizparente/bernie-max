/*
 * render.h - Draws a Game onto an SDL renderer at logical resolution.
 */
#ifndef BERNIE_RENDER_H
#define BERNIE_RENDER_H

#include <SDL.h>
#include <stdbool.h>

#include "presentation/fx.h"
#include "world/game.h"
#include "render/sprites.h"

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

/*
 * The scenery behind everything: clears the screen and draws the backdrop, the
 * screen's vignette, the shooting star and the snow far behind, for a camera
 * `camera_px` pixels along. render_world() starts with it, and so does the map.
 */
void render_sky(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx,
                int camera_px);

/*
 * Just the world of render_game(): the clear, backdrop, tiles, characters,
 * effects and lighting, but none of the game's own overlays (the countdown after
 * a fall, the money counter, the hitboxes). The menu draws its world with this.
 */
void render_world(SDL_Renderer *renderer, const SpriteSheet *sheet,
                  const Game *game, const Fx *fx);

#endif /* BERNIE_RENDER_H */
