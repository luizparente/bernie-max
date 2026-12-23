/*
 * draw_halls_glasshouse.[ch] - The Frozen Conservatory's glass walls (the Snow Queen's Halls' optional way): arched panes in silver frames between its floor and its roof, frost in their
 * corners and frozen vines hung from the top, so the room over the hall reads as a glasshouse and not as a shelf. Behind everything that stands in it.
 */
#ifndef BERNIE_RENDER_DRAW_HALLS_GLASSHOUSE_H
#define BERNIE_RENDER_DRAW_HALLS_GLASSHOUSE_H

#include <SDL.h>

#include "world/game.h"

void draw_halls_glasshouse(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif
