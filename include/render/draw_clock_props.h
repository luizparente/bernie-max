/*
 * draw_clock_props.[ch] - The tower's still things (world/clock_props.h): floor clutter, machines, the panel, the great bell, and the cog coin. Composed art (clock_prop_art.h).
 */
#ifndef BERNIE_DRAW_CLOCK_PROPS_H
#define BERNIE_DRAW_CLOCK_PROPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/clock_props.h"
#include "world/game.h"

/* One thing standing with the middle of its base at screen (sx, floor_y). */
void draw_clock_prop_at(SDL_Renderer *renderer, const ClockProp *prop, int sx, int floor_y, float time);

void draw_clock_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_CLOCK_PROPS_H */
