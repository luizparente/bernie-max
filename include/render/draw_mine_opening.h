/*
 * draw_mine_opening.[ch] - The way out at the end of Abandoned Mine (the user, 2026-12-18: "add the exit from the mine at the end of the mine stage, like you did for the caverns"): a tall arch in the
 * wall behind the lift cage and the pole (MINE_OPENING_COLS wide: the roof is off the whole surface bank already), and through it the bright day of the stage that comes next, its own backdrop
 * (backdrop_lake_draw: the same sky, sun-warmed mountains and snowy pines, sliding with the camera as a window onto the outside would) with the mast and torn sails of a ship frozen into the ice far off,
 * the next stage's wreck. Round it a lip of the mine's cold rock, rock filling the corners above the arch, fangs of stone hanging from its crown, drifts blown in over the sill and flakes falling in the
 * light. It is drawn with the wall, under the tiles and Bernie, and the exit light (mine_light.c) lifts the dark over it. Scenery only.
 */
#ifndef BERNIE_DRAW_MINE_OPENING_H
#define BERNIE_DRAW_MINE_OPENING_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_mine_opening(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int camera_px, float time);

#endif /* BERNIE_DRAW_MINE_OPENING_H */
