/*
 * draw_kite_scouts.[ch] - The Snow Fort's Kite Scouts and their bombs: a patched diamond kite over a tiny snow soldier in a red scarf, streamers fluttering; the kite tips as it rocks, the pouch swings out, and the snowball bomb falls with a spark on its fuse and bursts into a puff of snow.
 */
#ifndef BERNIE_DRAW_KITE_SCOUTS_H
#define BERNIE_DRAW_KITE_SCOUTS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

#include "npc/kite_scout.h"

/* One scout with the bottom of its box at screen pixel (sx, sy). The box is KITE_RADIUS (tuning.h) either side of its middle; border-tested. */
void draw_kite_scout_at(SDL_Renderer *renderer, const KiteScout *scout, int sx, int sy);

/* One bomb (falling, or bursting into its puff) with its top left at screen pixel (sx, sy). */
void draw_kite_bomb_at(SDL_Renderer *renderer, const KiteBomb *bomb, int sx, int sy);

void draw_kite_scouts(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_KITE_SCOUTS_H */
