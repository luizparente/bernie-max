/*
 * draw_scuttlers.[ch] - The Icebound Wreck's Barnacle Scuttlers: a big crab living in a hollowed cannonball (dark iron dome crusted with barnacles and frost, a ring of rivets), blue-white
 *   legs that scuttle sideways, one oversized claw in front, eyes on stalks. Painted per pixel from parts (render/part_shapes.h) so a thrown one can tumble. Tucked, the legs vanish
 *   under the shell and it shivers. Frozen, the crab itself goes ice blue (render/frost.h).
 */
#ifndef BERNIE_DRAW_SCUTTLERS_H
#define BERNIE_DRAW_SCUTTLERS_H

#include <SDL.h>

#include "npc/scuttler.h"
#include "render/sprites.h"
#include "world/game.h"

/* One crab with its feet at screen pixel (sx, sy). The box is SCUTTLER_RADIUS (tuning.h) either side of its middle; border-tested. */
void draw_scuttler_at(SDL_Renderer *renderer, const Scuttler *scuttler, int sx, int sy);

void draw_scuttlers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_SCUTTLERS_H */
