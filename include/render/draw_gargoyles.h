/*
 * draw_gargoyles.[ch] - The Chime Gargoyles: weathered stone with chipped wings, a dented brass bell on its back and a clapper-hammer. Composed frames (clock_gargoyle_art.h); the ring of sound is draw_chime_ring.h.
 */
#ifndef BERNIE_DRAW_GARGOYLES_H
#define BERNIE_DRAW_GARGOYLES_H

#include <SDL.h>

#include "npc/gargoyle.h"
#include "render/sprites.h"
#include "world/game.h"

/* One gargoyle with its feet at screen pixel (sx, sy). */
void draw_gargoyle_at(SDL_Renderer *renderer, const Gargoyle *gargoyle, int sx, int sy);

void draw_gargoyles(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_GARGOYLES_H */
