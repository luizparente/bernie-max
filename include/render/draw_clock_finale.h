/*
 * draw_clock_finale.[ch] - Midnight: the tower shudders as its works start again.
 */
#ifndef BERNIE_DRAW_CLOCK_FINALE_H
#define BERNIE_DRAW_CLOCK_FINALE_H

#include <SDL.h>

#include "world/game.h"

/* At midnight the whole tower shudders back into motion: throws the frame a pixel or two for CLOCK_SHUDDER_SECONDS. True when thrown (end it with draw_quake_end). */
bool draw_clock_shudder_begin(SDL_Renderer *renderer, const Game *game, int view_w);

#endif /* BERNIE_DRAW_CLOCK_FINALE_H */
