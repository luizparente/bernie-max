/*
 * draw_attic.[ch] - The Elf Workshop's hidden loft: its plank wall and warm lamp behind the gift boxes (`draw_attic_back`, before the tiles), and the trap-door hatch in its floor that
 *   swings open when the last elf is free (`draw_attic_hatch`, after them).
 */
#ifndef BERNIE_DRAW_ATTIC_H
#define BERNIE_DRAW_ATTIC_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_attic_back(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);
void draw_attic_hatch(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_ATTIC_H */
