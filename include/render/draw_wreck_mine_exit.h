/*
 * draw_wreck_mine_exit.[ch] - Where Bernie has come from, at the very start of the Icebound Wreck (the user, 2026-12-18: "add the exit of the mine on the far left (that was the previous stage Bernie
 * is coming from)"): the mouth of the Abandoned Mine, a hump of brown rock under a cap of snow with a timber frame (two posts, a lintel and braces) round a black tunnel, a lantern swinging in the
 * doorway with a warm glow breathing over the ice, a board with a pickaxe on it, icicles on the lintel, and the mine's rails running out over the ice to a broken end. Scenery only: nothing about the
 * level or what he can do changes; drawn behind him and the tiles, only in the wreck.
 */
#ifndef BERNIE_DRAW_WRECK_MINE_EXIT_H
#define BERNIE_DRAW_WRECK_MINE_EXIT_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The exit's reach to the right of the world's left edge, px (the border test's box: the rails run out furthest). */
#define MINE_EXIT_REACH_X 62

void draw_wreck_mine_exit(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_WRECK_MINE_EXIT_H */
