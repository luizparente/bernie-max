/*
 * draw_countdown.[ch] - The respawn countdown in the middle of the screen
 *   after a fall.
 */
#ifndef BERNIE_DRAW_COUNTDOWN_H
#define BERNIE_DRAW_COUNTDOWN_H

#include <SDL.h>

#include "world/game.h"

void draw_respawn_countdown(SDL_Renderer *renderer, const Game *game,
                            int view_w);

#endif /* BERNIE_DRAW_COUNTDOWN_H */
