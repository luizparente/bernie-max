/*
 * draw_debris.[ch] - The pieces of a broken present or cane, cut from their
 *   sprite and spun in quarter turns.
 */
#ifndef BERNIE_DRAW_DEBRIS_H
#define BERNIE_DRAW_DEBRIS_H

#include "presentation/fx.h"
#include "render/sprites.h"
#include "world/levelgen.h"

/* Each fragment is a slice of the broken block's own art, tumbling in 90
 * degree steps so it stays crisp pixel art. */
void draw_debris(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const DebrisPool *pool, const Fx *fx, int origin_x, LevelTheme theme);

#endif /* BERNIE_DRAW_DEBRIS_H */
