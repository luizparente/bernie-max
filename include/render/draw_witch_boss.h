/*
 * draw_witch_boss.[ch] - The Witch of the two fights on the screen: her rig in the attitude of the moment, her hexes and skulls (with the grit that warns of them), the stars over her when she
 * is dizzy, and the green stars round his head when she has caught him.
 */
#ifndef BERNIE_DRAW_WITCH_BOSS_H
#define BERNIE_DRAW_WITCH_BOSS_H

#include <SDL.h>

#include "world/game.h"

void draw_witch_boss(SDL_Renderer *renderer, const Game *game, int camera_px);
void draw_witch_shots(SDL_Renderer *renderer, const Game *game, int camera_px);

#endif /* BERNIE_DRAW_WITCH_BOSS_H */
