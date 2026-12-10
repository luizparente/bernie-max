/*
 * sprite_icy_sword.[ch] - The Icy Sword: planted in the ice, carried, wound back, held out, and mid-strike.
 *
 * An epic warrior's sword carved from ice: a long, pointed, double-edged blade with a lit fuller and a facet down each side, a swept silver-ice
 * crossguard with a notch at each end, a wrapped hilt and a glowing pommel gem, outlined dark blue like every sprite and wrapped in a faint
 * dithered halo of pale blue (the glow; the live glow and the plasma sparks are the renderer's and fx's, over it). It is painted from one
 * description (a blade swept along a line, as the candy canes are) so planted, carried and swung it is the same sword, and the sprites sit
 * in the same slots as the cane's (the same grips), so the renderer picks the one or the other by whether the cane is icy.
 */
#ifndef BERNIE_SPRITE_ICY_SWORD_H
#define BERNIE_SPRITE_ICY_SWORD_H

#include "render/sprite_art.h"

/* Puts this thing's sprites into the table of definitions. */
void icy_sword_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_ICY_SWORD_H */
