/*
 * draw_bats.[ch] - The cave's bats.
 */
#ifndef BERNIE_DRAW_BATS_H
#define BERNIE_DRAW_BATS_H

#include "presentation/fx.h"
#include "render/sprites.h"

/*
 * ---- The bat ---------------------------------------------------------------------------------------
 * A small furry bat, brown and grey with a pale chest and muzzle: a round head under two big pointed ears (pink inside),
 * ember eyes that glow once it is awake (a lit halo about them), a torso with two tiny feet, and wings of dark plum
 * membrane on a bony arm with three fingers, the trailing edge scalloped between their tips. Asleep it is wrapped in its
 * wings, head down, and sunk in the roof so that only its ears show below the rock (one flicks now and then); waking, it
 * pushes out of the rock, turns over, unwraps and drops. The pose comes from bat_pose; it is painted in whole pixels
 * every frame by asking, for each screen pixel, what colour the (turned) picture has there, so no tilt leaves holes
 * and nothing is scaled.
 */
void draw_bats(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_BATS_H */
