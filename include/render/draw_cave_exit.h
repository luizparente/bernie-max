/*
 * draw_cave_exit.[ch] - The way out at the end of the Ember Caverns (the user, 2026-12-10: "a big opening, hinting at the bright snowy
 *   day outside, a little peek into the stage that's to come next"): a tall arch in the far wall behind the goal pole, and through it
 *   Glimmer Lake's own day, the very backdrop of the next stage (backdrop_lake_draw, so it is the same sky, sun-warmed mountains and
 *   snowy pines, and it slides with the camera as a window onto the outside would). Round it a lip of the cave's rock with stalactite fangs,
 *   drifts of snow blown in over its sill, a few flakes falling in the light, and a cool glow spilling onto the dark cave. Scenery only: it is
 *   drawn with the wall, behind the tiles and Bernie, and it never touches the game.
 */
#ifndef BERNIE_DRAW_CAVE_EXIT_H
#define BERNIE_DRAW_CAVE_EXIT_H

#include "render/sprites.h"
#include "world/game.h"

#define CAVE_EXIT_COLS 12           /* the opening is this many tiles wide, centred on the goal pole's column */

void draw_cave_exit(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int camera_px, float time);

#endif /* BERNIE_DRAW_CAVE_EXIT_H */
