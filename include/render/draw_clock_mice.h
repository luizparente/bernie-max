/*
 * draw_clock_mice.[ch] - The clock-mice: each under a glass dome on a little brass-bound plinth, pawing at the glass; the dome cracks; free, it bounces and throws up its paws. Composed frames (clock_mouse_art.h), four waistcoats.
 */
#ifndef BERNIE_DRAW_CLOCK_MICE_H
#define BERNIE_DRAW_CLOCK_MICE_H

#include <SDL.h>

#include "npc/villager.h"
#include "render/sprites.h"
#include "world/game.h"

/* One mouse whose plinth (or feet) stand with their middle at screen (sx, floor_y). */
void draw_mouse_at(SDL_Renderer *renderer, const Villager *mouse, int sx, int floor_y, float time);

void draw_clock_mice(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_CLOCK_MICE_H */
