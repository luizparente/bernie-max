/*
 * draw_scarf.[ch] - Bernie's scarf (and the snowmen's) as a chain of striped
 *   nodes.
 */
#ifndef BERNIE_DRAW_SCARF_H
#define BERNIE_DRAW_SCARF_H

#include <SDL.h>

#include "player/outfit.h"
#include "presentation/bernie_anim.h"

/*
 * A scarf's chain as 2px links, outlined, the first `count` of `nodes`; the
 * links take the colours of `stripe` in turn, each with a shaded corner away
 * from the moon.
 */
void draw_scarf_chain(SDL_Renderer *renderer, const ScarfNode *nodes,
                      int count, int origin_x, uint32_t outline,
                      const uint32_t stripe[2],
                      const uint32_t stripe_shade[2]);

/* The scarf of `outfit`, striped with white: a chain of 2px links, outlined, tail behind him. */
void draw_scarf(SDL_Renderer *renderer, const BernieAnim *anim,
                const Outfit *outfit, int origin_x, int nodes);

#endif /* BERNIE_DRAW_SCARF_H */
