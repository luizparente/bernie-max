/*
 * draw_thin_cracks.[ch] - The cracks in the lake's thin ice.
 *
 * Thin ice is the very same ice as the floor (the user, 2026-12-10: its colour was wrong, "it just cracks"): what gives it away is that
 * it breaks. From the moment something steps on a patch, cracks creep out of that spot through the ice in the picture of a glassy slab seen
 * from the side: jagged fractures running down from the surface and along the slab's middle, forking as they go, reaching further the
 * nearer the end (thin_ice_progress), widening and gaping, white at their lip; as the end comes the water wells up out of them over the
 * surface and the whole patch shudders. Before it is stepped on, a patch has nothing but a hairline or two, hardly there (a fair tell).
 * Drawn over the tiles, read-only on the game, deterministic: every crack is a pure function of its patch and the progress.
 */
#ifndef BERNIE_DRAW_THIN_CRACKS_H
#define BERNIE_DRAW_THIN_CRACKS_H

#include <SDL.h>

#include "world/game.h"

/* Draws the cracks of every thin patch that can be on screen. `time` is the seconds since the level began (the shudder and the welling water). */
void draw_thin_cracks(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_THIN_CRACKS_H */
