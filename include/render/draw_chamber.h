/*
 * draw_chamber.[ch] - The catacombs' furniture: torches, skulls, the secret passage, Santa and the cage round him; and the lights that cut the dark there.
 */
#ifndef BERNIE_DRAW_CHAMBER_H
#define BERNIE_DRAW_CHAMBER_H

#include <SDL.h>

#include "world/game.h"

void draw_chamber_wall(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);
void draw_chamber_actors(SDL_Renderer *renderer, const Game *game, int camera_px, float time);
void draw_chamber_dark(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);

#endif /* BERNIE_DRAW_CHAMBER_H */
