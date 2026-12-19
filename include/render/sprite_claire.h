/*
 * sprite_claire.[ch] - Claire's frames (see the .c): drawn in his poses, so `bernie_anim` animates her too.
 */
#ifndef BERNIE_SPRITE_CLAIRE_H
#define BERNIE_SPRITE_CLAIRE_H

#include "player/player_frames.h"
#include "render/sprite_art.h"
#include "render/sprite_seated.h"

/* Puts this thing's sprites into the table of definitions. */
void claire_sprites_define(SpriteDef *defs);

/* Claire sitting on the sledge, facing right, upright, as a grid of glyphs (sprite_seated.h): her own bitmaps in new places. */
void claire_seated_grid(SeatedGrid grid, SeatedLook look, SeatedPart part);

/* Her sprite for one of his poses: the same pose where she has it drawn, else the nearest (standing; the apex of a jump for the somersault and the throws in the air). */
SpriteId claire_sprite_for(PlayerFrame frame);

#endif /* BERNIE_SPRITE_CLAIRE_H */
