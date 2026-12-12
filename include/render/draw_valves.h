/*
 * draw_valves.[ch] - The Elf Workshop's valve wheels and levers: a red handwheel on a brass stand that spins when struck, or a brass lever box that throws over; both shut the steam vents of their group.
 */
#ifndef BERNIE_DRAW_VALVES_H
#define BERNIE_DRAW_VALVES_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_valves(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_VALVES_H */
