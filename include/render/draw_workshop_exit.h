/*
 * draw_workshop_exit.[ch] - The way out of the Elf Workshop: the packing wing's windows along the last stretch, each with a locked-up elf's silhouette looking out
 *   (they cheer, hopping and waving, once he has reached the pole). Nothing else appears at the end: a grey sleigh-runner rail used to roll out of the belt as he crossed
 *   the pole and the user had it removed (2026-12-12).
 */
#ifndef BERNIE_DRAW_WORKSHOP_EXIT_H
#define BERNIE_DRAW_WORKSHOP_EXIT_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The windows (behind everything of his). */
void draw_workshop_exit_windows(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_WORKSHOP_EXIT_H */
