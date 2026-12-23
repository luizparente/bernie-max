/*
 * draw_halls_chandeliers.[ch] - The crystal chandeliers of the Snow Queen's Halls: the great one on its chain, whose gold-and-silver deck he rides as it swings (eight drawings: the chain leans, the
 * prisms hang back behind it, the glints travel), and the cluster of icicles hung from the vault. Each hangs from a chain that runs up off the screen.
 */
#ifndef BERNIE_DRAW_HALLS_CHANDELIERS_H
#define BERNIE_DRAW_HALLS_CHANDELIERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

#define CHANDELIER_SWING_FRAMES 8

/* How far (px) the deck is from the middle of its swing in drawing `step`. */
int halls_chandelier_offset(int step);

/* The great chandelier: its deck `w` px wide, its top at screen row `deck_y`, the middle of its swing at screen column `x`. */
void draw_halls_chandelier(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int deck_y, int w, int step, float time);

/* Every chandelier of the halls. */
void draw_halls_chandeliers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HALLS_CHANDELIERS_H */
