/*
 * draw_scarecrows.[ch] - Reindeer Stables' Straw Scarecrows: a tall, lopsided figure stuffed with straw, a burlap sack for a head with two mismatched button eyes and a crooked stitched grin under a battered hat
 *   (three hats and patch colours, rolled at spawn), a patched coat with a rope belt, straw bursting from its collar, cuffs and boots, and a pitchfork held out in front: it cocks the fork back with the tines glinting
 *   (the warning) and stabs. Loose straw streams behind it as it shuffles. Painted per pixel from parts (render/part_shapes.h), lit from the upper right. The creature itself goes ice-blue when frozen.
 */
#ifndef BERNIE_DRAW_SCARECROWS_H
#define BERNIE_DRAW_SCARECROWS_H

#include <SDL.h>

#include "npc/scarecrow.h"
#include "render/sprites.h"
#include "world/game.h"

/* One scarecrow with its feet at screen pixel (sx, sy). */
void draw_scarecrow_at(SDL_Renderer *renderer, const Scarecrow *scarecrow, int sx, int sy);

void draw_scarecrows(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_SCARECROWS_H */
