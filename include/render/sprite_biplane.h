/*
 * sprite_biplane.[ch] - The red biplane that ends Glimmer Lake (the user, 2026-12-10: "a red biplane at the very end of this stage, facing
 *   rightwards", from six reference photos of Stearman trainers: red, a cream stripe, a round radial engine, two open cockpits, an upper wing
 *   forward of the lower on N-struts and wires, a tall tail, two big wheels).
 *
 * One sprite, BIPLANE_W x BIPLANE_H, painted pixel by pixel from shapes in the game's own style: a dark outline round everything, a lit top,
 * a shaded belly. The wings are drawn the way an arcade draws a biplane seen a little from the side: slim planks that rise towards the
 * nose, the near ones in front. The propeller is not in it: draw_biplane spins it (BIPLANE_PROP_X/Y say where the hub is).
 */
#ifndef BERNIE_SPRITE_BIPLANE_H
#define BERNIE_SPRITE_BIPLANE_H

#include "render/sprite_art.h"

#define BIPLANE_W 88
#define BIPLANE_H 46
#define BIPLANE_PROP_X 78       /* the propeller hub, in the sprite's own pixels */
#define BIPLANE_PROP_Y 26
#define BIPLANE_WHEEL_BOTTOM 45 /* the sprite row under the tyres: it sits on the ice */

/* Puts this thing's sprite into the table of definitions. */
void biplane_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_BIPLANE_H */
