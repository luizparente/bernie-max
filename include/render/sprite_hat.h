/*
 * sprite_hat.[ch] - The hats Bernie can wear: each hand-drawn twice, from the side (facing right) and from behind (on a ladder).
 *
 * His head fills his frame to its top row, so a hat cannot be painted into the frame: it is a sprite of its own, laid over him
 * (render/draw_hat.h). Its box is bigger than his 14 x 12 head on every side but the bottom; the head's corner is at
 * (HAT_HEAD_X, HAT_HEAD_Y) in it. A hat hides his crown and its tuft and leaves his fringe and his eyes.
 */
#ifndef BERNIE_SPRITE_HAT_H
#define BERNIE_SPRITE_HAT_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void hat_sprites_define(SpriteDef *defs);

/* The sprite of a hat (not HAT_NONE). */
SpriteId sprite_hat(Hat hat, HatView view);

/* The colour of a glyph in the art of `hat`: a digit is one of its own tones, a letter the game's palette. False for an empty one. */
bool hat_colour(Hat hat, char glyph, uint32_t *rgb);

#endif /* BERNIE_SPRITE_HAT_H */
