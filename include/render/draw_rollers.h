/*
 * draw_rollers.[ch] - The Elf Workshop's toy chutes and the toys that roll out of them: a brass pipe down from the roof flaring into a funnel, and glossy marbles, striped beach balls and spoked wooden wheels that spin as they roll and burst into confetti when popped.
 */
#ifndef BERNIE_DRAW_ROLLERS_H
#define BERNIE_DRAW_ROLLERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_rollers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_ROLLERS_H */
