/*
 * draw_wreck_props.[ch] - The Icebound Wreck's scenery props on the deck and the ice: gold doubloons, a jewelled goblet, a broken cutlass, a flintlock pistol, a torn sail, a frozen rope coil, a rum cask,
 *   a tattered map, an open treasure chest, a pirate flag, a lantern on a post, the ship's bell (it swings when rung), a dead cannon and the ship's wheel. Flag and bell are drawn in front of Bernie
 *   (`front` true); the rest behind him.
 */
#ifndef BERNIE_DRAW_WRECK_PROPS_H
#define BERNIE_DRAW_WRECK_PROPS_H

#include <SDL.h>
#include <stdbool.h>

#include "render/sprites.h"
#include "world/game.h"

/* The box a prop is painted in: this many pixels either side of its middle, and up from its floor (border-tested). */
#define WRECK_PROP_REACH_X 14
#define WRECK_PROP_REACH_UP 34

/* One prop with its floor at screen pixel (sx, sy). */
void draw_wreck_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const WreckProp *prop, int sx, int sy, float time);

/* The props that are in front of him (`front`) or behind him. */
void draw_wreck_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time, bool front);

#endif /* BERNIE_DRAW_WRECK_PROPS_H */
