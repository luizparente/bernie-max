/*
 * draw_lava_spits.[ch] - The blobs of fire the lakes throw up.
 */
#ifndef BERNIE_DRAW_LAVA_SPITS_H
#define BERNIE_DRAW_LAVA_SPITS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/lava_spit.h"

/*
 * Each blob is a ball of molten rock, a white-hot core in a yellow then orange sheath that flickers between a round and a
 * stretched shape, with a short tail of cooling blobs behind it along the way it is going (so it is seen to rise and to
 * fall), and a fire glow all round. Added to what is behind it, never smoothed. Drawn before the lava itself, so it comes
 * up out of the surface.
 */
void draw_lava_spits(SDL_Renderer *renderer, const SpriteSheet *sheet, const LavaSpitField *spits, int origin_x,
                     float time);

#endif /* BERNIE_DRAW_LAVA_SPITS_H */
