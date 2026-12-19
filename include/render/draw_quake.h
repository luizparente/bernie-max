/*
 * draw_quake.[ch] - The picture thrown by the mine's earthquake (see world/quake.h): the whole frame, HUD and all, is shifted by the jolt of the tick (up to QUAKE_SHAKE_X_PX across and
 * QUAKE_SHAKE_Y_PX up and down) and the edge the shift uncovers is black (in the mine's dark it is never seen as a gap). `draw_quake_begin` starts it, `draw_quake_end` puts the frame back.
 * Nothing is moved while it is still, and what the picture does never feeds back (it only reads the quake's clock).
 */
#ifndef BERNIE_DRAW_QUAKE_H
#define BERNIE_DRAW_QUAKE_H

#include <SDL.h>

#include "world/game.h"

/* True when it shifted the frame (and `draw_quake_end` is due). */
bool draw_quake_begin(SDL_Renderer *renderer, const Game *game, int view_w);

void draw_quake_end(SDL_Renderer *renderer, bool shifted);

#endif /* BERNIE_DRAW_QUAKE_H */
