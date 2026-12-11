/*
 * draw_witch.[ch] - The witch on her broom at the end of Aurora Ridge (see npc/witch.h), painted per pixel from shapes at any size and any turn.
 *
 * Her picture faces right with y down and the middle of the broom at the origin: a straw-bristled broom with a red twine binding, a robe of purple under
 * a black-violet cape that streams behind her, striped stockings and curled boots, a green face with a hooked nose, a pointed chin, a glowing yellow eye
 * under a scowl and a mouth that opens into her cackle (teeth, tongue), streaming orange hair, and a tall bent black hat with a wine band, a gold buckle
 * and a star. While she laughs her head is thrown back and her shoulders heave with every "ha" (Witch.laugh, Witch.ha). witch_point is the transform
 * from this picture to the screen; the painter samples through its inverse, so she is as crisp at her smallest as at her biggest, loop-the-loop included.
 * Drawn last of all, over everything (she flies in front of the plane).
 */
#ifndef BERNIE_DRAW_WITCH_H
#define BERNIE_DRAW_WITCH_H

#include <SDL.h>

#include "npc/witch.h"

#define WITCH_REACH 50          /* design px from the middle of her broom to the farthest pixel of her picture (the bristles' ends, the hat's tip, the hair) in any pose, + the outline */

/* The painted radius at her size: WITCH_REACH scaled, and 2 px more. */
int witch_paint_radius(float scale);

/* Paints her (if she is flying). */
void draw_witch(SDL_Renderer *renderer, const Witch *witch);

#endif /* BERNIE_DRAW_WITCH_H */
