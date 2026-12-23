/*
 * draw_cog_beetles.[ch] - The Cog Beetles: a brass beetle whose shell is a turning cogwheel, on ticking spring legs. Composed frames (clock_beetle_art.h), one drawing per pose and none stretched.
 */
#ifndef BERNIE_DRAW_COG_BEETLES_H
#define BERNIE_DRAW_COG_BEETLES_H

#include <SDL.h>

#include "npc/cog_beetle.h"
#include "render/sprites.h"
#include "world/game.h"

/* One cog beetle with its feet at screen pixel (sx, sy). */
void draw_cog_beetle_at(SDL_Renderer *renderer, const CogBeetle *beetle, int sx, int sy);

void draw_cog_beetles(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_COG_BEETLES_H */
