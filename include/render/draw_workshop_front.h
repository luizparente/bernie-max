/*
 * draw_workshop_front.[ch] - What hangs and drifts in front of the Elf Workshop's action: a string of coloured lights sagging across the top of the screen
 *   (it moves faster than the scenery behind: it is nearer) and warm dust motes turning in the lamplight, thicker toward the boiler hall. Both stay out of the
 *   way: nothing is drawn over Bernie's face (the lights are at the very top, the motes are single pixels).
 */
#ifndef BERNIE_DRAW_WORKSHOP_FRONT_H
#define BERNIE_DRAW_WORKSHOP_FRONT_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_workshop_front(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int camera_px, int view_w, float time);

#endif /* BERNIE_DRAW_WORKSHOP_FRONT_H */
