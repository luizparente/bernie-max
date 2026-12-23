/*
 * draw_graveyard.[ch] - The Cold Cemetery's furniture and its dead: headstones, mausoleums, dead trees and railings; crows (that drop little skulls), ghosts, Grave Crawlers and the skeletons
 * (those of the catacombs too).
 */
#ifndef BERNIE_DRAW_GRAVEYARD_H
#define BERNIE_DRAW_GRAVEYARD_H

#include <SDL.h>

#include "world/game.h"

void draw_graveyard_wall(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);
void draw_graveyard_dead(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);

#endif /* BERNIE_DRAW_GRAVEYARD_H */
