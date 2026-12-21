/*
 * draw_portcullises.[ch] - The Snow Fort's portcullises: iron-shod bars of frozen timber that drop across the maze's corridor, and their lever boxes.
 */
#ifndef BERNIE_DRAW_PORTCULLISES_H
#define BERNIE_DRAW_PORTCULLISES_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_portcullises(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_PORTCULLISES_H */
