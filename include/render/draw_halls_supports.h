/*
 * draw_halls_supports.[ch] - The pillars and chains that hold the halls' ledges (world/halls_supports.h): a slim fluted column of silver with a gold capital and a small foot, or two gold eyes and a
 * chain up into the vault. The chains are drawn behind the mirrors (they end behind the frames), the pillars before them: a ledge in front of a mirror stands on a pillar in front of it (the
 * user, 2026-12-23: the mirror hid it and the ledge seemed to float).
 */
#ifndef BERNIE_RENDER_DRAW_HALLS_SUPPORTS_H
#define BERNIE_RENDER_DRAW_HALLS_SUPPORTS_H

#include <SDL.h>

#include "world/game.h"

/* The chains, or else the pillars. */
void draw_halls_supports(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, bool chains);

#endif
