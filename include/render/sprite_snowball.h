/*
 * sprite_snowball.[ch] - Snowballs: the small flying one and its burst, and
 *   the round ball painter the snowmen are made from.
 */
#ifndef BERNIE_SPRITE_SNOWBALL_H
#define BERNIE_SPRITE_SNOWBALL_H

#include "render/sprite_art.h"

typedef struct Ball {
    float cx, cy, rx, ry;
} Ball;

/* The snowball, 8x8: flying, and in Bernie's hands. */
extern const Bitmap k_snowball;

/* A shaded ball of snow; `over` (rx = 0 for none) shades it where it is near. */
void paint_snowball(SDL_Surface *s, int ox, int oy, Ball b, Ball over);

/* Puts this thing's sprites into the table of definitions. */
void snowball_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_SNOWBALL_H */
