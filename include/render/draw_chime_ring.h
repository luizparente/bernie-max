/*
 * draw_chime_ring.[ch] - The Chime Gargoyle's ring of sound: two wavefronts running both ways along the floor from its feet, a fainter arch over them and notes shaken loose; it thins as it spreads. A pure function of the radius.
 */
#ifndef BERNIE_DRAW_CHIME_RING_H
#define BERNIE_DRAW_CHIME_RING_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The ring of radius `radius` px whose middle stands on screen row `floor_y` at x `cx`. */
void draw_chime_ring_at(SDL_Renderer *renderer, int cx, int floor_y, float radius);

void draw_chime_rings(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CHIME_RING_H */
