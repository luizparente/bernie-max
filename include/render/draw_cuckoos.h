/*
 * draw_cuckoos.[ch] - The Cuckoo Sentries: a carved and painted wooden cuckoo with a wind-up key, out of its clock door (draw_clock_doors.h). Composed frames (clock_cuckoo_art.h).
 */
#ifndef BERNIE_DRAW_CUCKOOS_H
#define BERNIE_DRAW_CUCKOOS_H

#include <SDL.h>

#include "npc/cuckoo.h"
#include "render/sprites.h"
#include "world/game.h"

/* One cuckoo with its feet at screen pixel (sx, sy). */
void draw_cuckoo_at(SDL_Renderer *renderer, const Cuckoo *cuckoo, int sx, int sy);

void draw_cuckoos(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CUCKOOS_H */
