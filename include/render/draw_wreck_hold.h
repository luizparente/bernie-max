/*
 * draw_wreck_hold.[ch] - The dark inside of the Icebound Wreck's flooded hold: under the lid of the rigging deck, between its hatches, the open air of the crawl spaces is painted as the ship's black
 *   interior (ribs of old planking and a few frozen drips) so that the sky and masts do not show through a closed hull. Drawn under the tiles, so the floor, ladders and nets stay in front.
 */
#ifndef BERNIE_DRAW_WRECK_HOLD_H
#define BERNIE_DRAW_WRECK_HOLD_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_wreck_hold(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_WRECK_HOLD_H */
