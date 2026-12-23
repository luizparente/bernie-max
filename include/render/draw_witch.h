/*
 * draw_witch.[ch] - The witch on her broom at the end of Aurora Ridge (see npc/witch.h): the one Evil Witch of the whole game (draw_witch_rig.h; the user, 2026-12-22: "you should use the same
 * sprite on both stages"), placed by the pass's own script: her size, her way round the loop and the heave of each "ha" of the laugh the sound keeps time with. Drawn last of all, over everything.
 */
#ifndef BERNIE_DRAW_WITCH_H
#define BERNIE_DRAW_WITCH_H

#include <SDL.h>

#include "npc/witch.h"

#define WITCH_REACH 60          /* design px from her seat to the farthest pixel of her (the bristles' ends, the hat's tip) flying, + the outline */

/* The painted radius at her size: WITCH_REACH scaled, and 2 px more. */
int witch_paint_radius(float scale);

/* Paints her (if she is flying). */
void draw_witch(SDL_Renderer *renderer, const Witch *witch);

#endif /* BERNIE_DRAW_WITCH_H */
