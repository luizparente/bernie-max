/*
 * draw_cannoneers.[ch] - The Icebound Wreck's Frozen Cannoneers: a pirate gunner half-glazed in ice (tricorn hat, tattered coat, a pale face with ghost-green eyes, a beard of icicles) crouched behind
 *   a black deck cannon on its wheels, a brass-banded muzzle. Lighting the fuse the fuse sputters with a spark and the whole figure flashes; after the shot the cannon has slid back and a puff of smoke hangs at the
 *   muzzle. Hit once it reels. Painted per pixel from parts so a flung one tumbles. Cannonballs: iron spheres with a spark of rime, bursting into splinters.
 */
#ifndef BERNIE_DRAW_CANNONEERS_H
#define BERNIE_DRAW_CANNONEERS_H

#include <SDL.h>

#include "npc/cannoneer.h"
#include "render/sprites.h"
#include "world/game.h"

/* One gunner with its feet (the middle of gunner and cannon) at screen pixel (sx, sy). The box is CANNONEER_RADIUS (tuning.h) either side; border-tested. */
void draw_cannoneer_at(SDL_Renderer *renderer, const Cannoneer *cannoneer, int sx, int sy);

/* One cannonball with its middle at screen pixel (sx, sy); `splash` is its burst clock (0 flying). */
void draw_cannonball_at(SDL_Renderer *renderer, const Cannonball *ball, int sx, int sy);

void draw_cannoneers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CANNONEERS_H */
