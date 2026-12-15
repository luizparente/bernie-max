/*
 * draw_bell_ring.[ch] - The ring of the Winter Staff spreading in front of him: three curved fronts of silver and teal light with sparkles along them, wider and slower when
 * charged; and the calm bubble it makes, a dome of shimmering air where the wind does not blow (wind.h `calm_*`).
 */
#ifndef BERNIE_DRAW_BELL_RING_H
#define BERNIE_DRAW_BELL_RING_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_bell_ring(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

/* The calm bubble (only while it lasts), drawn over the world: its dome on the ground at the middle `calm_x`. */
void draw_bell_calm(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_BELL_RING_H */
