/*
 * sfx_balls.[ch] - Snowballs bursting on whatever they hit.
 */
#ifndef BERNIE_SFX_BALLS_H
#define BERNIE_SFX_BALLS_H

#include "sound/sfx.h"

/*
 * A ball that goes from flying to bursting has hit something. Unless it simply
 * flew out its lifetime in the air: that poof is not an impact.
 */
void sfx_observe_balls(Sfx *sfx, const Game *game, const ProjectilePool *pool,
                       int first);

#endif /* BERNIE_SFX_BALLS_H */
