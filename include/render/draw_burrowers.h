/*
 * draw_burrowers.[ch] - The worms that burst out of the cave floor.
 */
#ifndef BERNIE_DRAW_BURROWERS_H
#define BERNIE_DRAW_BURROWERS_H

#include "presentation/fx.h"
#include "render/sprites.h"

/*
 * ---- The worm in the floor ----------------------------------------------------------------------
 * Nothing shows while it is hidden. Trembling, the soil over it shivers: specks hop and a crack of darker earth opens.
 * Bursting out, the upper body of a caterpillar worm (the same segments and face as the walking worm: a pale ring, bristles,
 * feelers, a scowl and mandibles) rises from the floor, clipped at the floor line so it comes out of the ground rather than standing on
 * it; it leans toward him and its jaws snap; then it sinks back, the soil closing over it.
 */
void draw_burrowers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_BURROWERS_H */
