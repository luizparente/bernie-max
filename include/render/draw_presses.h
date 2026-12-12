/*
 * draw_presses.[ch] - The Elf Workshop's stamping presses: a steel ram hung from a housing under the roof with a warning lamp, ending in a hazard-striped iron plate that shudders when it is about to slam, and rings of sparks where it lands.
 */
#ifndef BERNIE_DRAW_PRESSES_H
#define BERNIE_DRAW_PRESSES_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_presses(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_PRESSES_H */
