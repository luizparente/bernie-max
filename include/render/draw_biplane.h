/*
 * draw_biplane.[ch] - The red biplane waiting at the end of Glimmer Lake, where the pole stands in the other stages: its sprite on the ice, its propeller (running from the first, ready to take off)
 *   and the same wheel hub and cowl gleam (draw_plane_trim.h) as the plane Bernie flies in Aurora Ridge (draw_flight.h): one aeroplane in both stages. Level, with an empty cockpit.
 */
#ifndef BERNIE_DRAW_BIPLANE_H
#define BERNIE_DRAW_BIPLANE_H

#include "render/sprites.h"
#include "world/game.h"

#define BIPLANE_TAIL_BEHIND_PX 4     /* the tail reaches this far left of the goal line he has to cross */

void draw_biplane(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_BIPLANE_H */
