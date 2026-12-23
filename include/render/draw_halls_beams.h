/*
 * draw_halls_beams.[ch] - The fixed prism beams of the Snow Queen's Halls: a pulsing one (it shoves him) flashes its warning and burns bright; a steady one only shines, faint.
 */
#ifndef BERNIE_DRAW_HALLS_BEAMS_H
#define BERNIE_DRAW_HALLS_BEAMS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_halls_beams(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HALLS_BEAMS_H */
