/*
 * draw_movers.[ch] - The Elf Workshop's moving platforms: iron-grating catwalks, wooden lift pallets hung from chains over a pulley, and piston platforms on a steel rod.
 */
#ifndef BERNIE_DRAW_MOVERS_H
#define BERNIE_DRAW_MOVERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_movers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_MOVERS_H */
