/*
 * draw_parrots.[ch] - The Icebound Wreck's Spectral Parrots: the ghost of a ship's parrot, pale ghost-green and frost white with a teal wing, a hooked golden beak, a glowing green eye and a
 *   trailing tail of mist-tipped feathers. Perched it folds its wings and bobs; squawking its beak gapes and a halo pulses; diving it leans nose-down, wings swept back. Painted per pixel from parts.
 */
#ifndef BERNIE_DRAW_PARROTS_H
#define BERNIE_DRAW_PARROTS_H

#include <SDL.h>

#include "npc/parrot.h"
#include "render/sprites.h"
#include "world/game.h"

/* One parrot with its middle at screen pixel (sx, sy). The box is PARROT_RADIUS (tuning.h) either side; border-tested. */
void draw_parrot_at(SDL_Renderer *renderer, const Parrot *parrot, int sx, int sy);

void draw_parrots(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_PARROTS_H */
