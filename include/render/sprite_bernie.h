/*
 * sprite_bernie.[ch] - Bernie's hand-drawn frames: head, eyes, mouths, torsos,
 *   arms, legs, climbing, ducking and the somersault ball, and the table that
 *   stacks them into one sprite per pose.
 */
#ifndef BERNIE_SPRITE_BERNIE_H
#define BERNIE_SPRITE_BERNIE_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void bernie_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_BERNIE_H */
