/*
 * draw_sleigh_scene.[ch] - Santa's sleigh and team: coming down in the cemetery for the children (two halves, so they climb in between), the ride over the sleeping world with the presents
 * going down, and the last screens: "The End", the fade and the dedication.
 */
#ifndef BERNIE_DRAW_SLEIGH_SCENE_H
#define BERNIE_DRAW_SLEIGH_SCENE_H

#include <SDL.h>
#include <stdbool.h>

#include "render/sprites.h"
#include "world/game.h"

/* In the cemetery: the team and the far side with Santa at the reins, then the near side. */
void draw_sleigh_landing_back(SDL_Renderer *renderer, const Game *game, int camera_px, float time);
void draw_sleigh_landing_front(SDL_Renderer *renderer, const Game *game, int camera_px, float time);

/* The whole screen of the ride or the last words; false while the game is still in its level. */
bool draw_finale_screen(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, float time);

/* The nine reindeer and the reins, the sleigh being at (x, y) on a screen `view_w` wide (world/sleigh_team.h); `standing` sets their hooves on the ground `y`, else they gallop. */
void draw_sleigh_team(SDL_Renderer *renderer, int x, int y, bool standing, float time, int view_w);

#endif /* BERNIE_DRAW_SLEIGH_SCENE_H */
