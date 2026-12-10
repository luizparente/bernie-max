/*
 * draw_biplane.[ch] - The red biplane waiting at the end of Glimmer Lake, where the pole stands in the other stages: its sprite on the ice and its
 *   propeller. The propeller turns slowly at idle (a blade you can follow) and blurs into a dithered disc with yellow tips the moment the
 *   stage is won (the engine has caught). Read-only: it only looks at the game.
 */
#ifndef BERNIE_DRAW_BIPLANE_H
#define BERNIE_DRAW_BIPLANE_H

#include "render/sprites.h"
#include "world/game.h"

#define BIPLANE_TAIL_BEHIND_PX 4     /* the tail reaches this far left of the goal line he has to cross */

void draw_biplane(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_BIPLANE_H */
