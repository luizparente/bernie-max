/*
 * draw_fireball.[ch] - The Fire Lantern's fireball and its trail.
 */
#ifndef BERNIE_DRAW_FIREBALL_H
#define BERNIE_DRAW_FIREBALL_H

#include <SDL.h>

#include "presentation/fx.h"
#include "render/sprites.h"

/*
 * ---- The fireball ---------------------------------------------------------------
 * A white-hot core in a yellow, then orange, sheath, about a snowball's size, that flickers between two shapes; a
 * bright fire glow all round it; behind it a long tapering tail of fire made of the places it has just been (blobs
 * that shrink and cool from yellow through orange to red). Where it meets rock it flares: a ring of flame growing
 * and thinning for FIREBALL_BURST_TIME. Added to what is behind it, never smoothed.
 */
void draw_fireball(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x,
                   float time);

#endif /* BERNIE_DRAW_FIREBALL_H */
