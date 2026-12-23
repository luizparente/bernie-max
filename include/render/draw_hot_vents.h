/*
 * draw_hot_vents.[ch] - The hot-vent grates (the game's SteamField, in the springs' dress): an iron grate set in the floor; a wisp at rest, small spits as the hiss warns, then a tall burst of
 * layered steam that hides what is behind it for a moment and thins away.
 */
#ifndef BERNIE_DRAW_HOT_VENTS_H
#define BERNIE_DRAW_HOT_VENTS_H

#include <SDL.h>

#include "world/game.h"

/* The grates themselves (behind the creatures). */
void draw_hot_vents(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w);

/* Their steam (in front of them). */
void draw_hot_vent_steam(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_VENTS_H */
