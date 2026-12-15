/*
 * draw_swordsmen.[ch] - Blizzard Pass's Bone Swordsmen: a skeleton in a rusted cap and a streaming indigo cloak with a rusted sword it raises (its outline pulses amber) and thrusts. Painted per pixel (skeleton_parts.h).
 */
#ifndef BERNIE_DRAW_SWORDSMEN_H
#define BERNIE_DRAW_SWORDSMEN_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* One swordsman with its feet at screen (sx, sy). */
void draw_swordsman_at(SDL_Renderer *renderer, const Swordsman *swordsman, int sx, int sy);

void draw_swordsmen(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_SWORDSMEN_H */
