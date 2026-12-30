/*
 * sprite_armor.[ch] - Bernie's knight armor (COSTUME_KNIGHT, player/outfit.h; approved by the user, 2026-12-30): his own frames in polished plate, silver with gold trim.
 *
 * The torsos are drawn by hand, one for each of his. His arms, legs, boots and the ball of the somersault are his own bitmaps, with every
 * run of cloth, skin or leather turned into a rounded plate lit from the right and a gold band where a sleeve ends and a boot begins: so a new
 * pose of his is in armor too. His head is as it always is; the helmet, its visor up, is a hat (HAT_KNIGHT, sprite_hat.c), and his scarf goes over it all.
 */
#ifndef BERNIE_SPRITE_ARMOR_H
#define BERNIE_SPRITE_ARMOR_H

#include "render/sprite_art.h"

/* Added to the `arg` of a painter of his: the same picture, in armor. */
#define ARMOR_ARG 0x10000

enum { ARMOR_GRID_MAX = 48 };       /* the largest grid armor_plate() is given: no smaller than SEATED_GRID */

extern const Bitmap k_armor_idle, k_armor_swing_a, k_armor_swing_b, k_armor_jump, k_armor_up, k_armor_punch, k_armor_back, k_armor_duck, k_armor_duck_a, k_armor_duck_b;

/* Turns the glyphs of a `w` x `h` grid (its rows `stride` apart) into plate. */
void armor_plate(char *grid, int stride, int w, int h);

/* Draws one layer of a frame of his, in armor, on the cell at (x, y). */
void armor_blit_layer(SDL_Surface *surface, const Layer *layer, int x, int y);

#endif /* BERNIE_SPRITE_ARMOR_H */
