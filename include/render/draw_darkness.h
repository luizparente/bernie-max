/*
 * draw_darkness.[ch] - The dark laid over a whole screen, cut by round lights that fade smoothly into it (the mine's dark, and the catacombs'). The lights are MineLight values already in screen pixels.
 */
#ifndef BERNIE_DRAW_DARKNESS_H
#define BERNIE_DRAW_DARKNESS_H

#define DARKNESS_RGB 0x04060cu       /* the dark's own colour, unless a place wants it blacker */

#include <stdint.h>

#include <SDL.h>

#include "world/mine_light.h"

/* How lit the screen pixel (x, y) is, 0 .. 1. */
float darkness_lit_at(const MineLight *lights, int count, int x, int y);

/* `depth` scales the blackness: 256 is the deepest (the mine's), less leaves more of the scenery showing everywhere. */
void draw_darkness(SDL_Renderer *renderer, const MineLight *lights, int count, int view_w, int depth, uint32_t rgb);

#endif /* BERNIE_DRAW_DARKNESS_H */
