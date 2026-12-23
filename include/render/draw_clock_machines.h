/*
 * draw_clock_machines.[ch] - The tower's moving works, each kind to its own painter (draw_clock_gear.h, _pendulum, _rail, _lift, _rack, _hand, _pawl, _weight, _spikes).
 */
#ifndef BERNIE_DRAW_CLOCK_MACHINES_H
#define BERNIE_DRAW_CLOCK_MACHINES_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_clock_machines(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

/* What holds the works up: axle posts and hangers, rail and guide stands. Drawn BEFORE the tiles, so a post runs behind the floor it stands on. */
void draw_clock_supports(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CLOCK_MACHINES_H */
