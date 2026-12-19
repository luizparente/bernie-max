/*
 * draw_wreck_movers.[ch] - The Icebound Wreck's moving platforms, which the generator lays in the movers of the workshop's field: the hoists (a cargo crate on two ropes, rising to a yardarm) and the
 * booms (a spar on a trolley line that carries him across a hatch). Without them he stood on nothing, "floating". Painted from the wreck's own wood, rope and iron (not the workshop's brass and chain).
 * The top of what is drawn is the top of what he stands on; nothing is painted beyond MOVER_THICK + WRECK_MOVER_BODY_PX under it.
 */
#ifndef BERNIE_DRAW_WRECK_MOVERS_H
#define BERNIE_DRAW_WRECK_MOVERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

#define WRECK_MOVER_BODY_PX 10      /* how far a hoist's crate hangs under the planks he stands on */

void draw_wreck_movers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_WRECK_MOVERS_H */
