/*
 * draw_belts.[ch] - The Elf Workshop's conveyor belts: a rubber tread with amber chevrons that run the way the belt does (and stop, flashing red, as a switching one shudders to a halt) over an iron housing, a turning cog at each end.
 */
#ifndef BERNIE_DRAW_BELTS_H
#define BERNIE_DRAW_BELTS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* Every belt tile in view, with its chevrons moving at the belt's speed. */
void draw_belts(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

/* How far the tread of this belt has run, in pixels, `time` seconds into the game (a switching belt runs back and forth, and stands still while it shudders). */
float belt_tread_offset(const Belt *belt, float time);

#endif /* BERNIE_DRAW_BELTS_H */
