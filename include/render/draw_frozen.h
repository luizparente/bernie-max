/*
 * draw_frozen.[ch] - The glitter on a creature frozen by the Icy Sword. The creature itself is what goes ice (render/frost.h: its own
 *   pixels light blue, snow on it, a glossy sheen; the penguins have frozen twin sprites): this only adds the shine on top, a few
 *   white four-point glints that twinkle in turn over its body, frost dust at its feet, and, as it thaws, drops of water falling off it.
 *   `box` is the creature's body on screen, `amount` is freeze_amount (1 just frozen, thinning to 0 as it thaws).
 *   Draw it after the creature, and call frost_begin(box corner, amount, time) before painting a pixel-painted creature.
 */
#ifndef BERNIE_DRAW_FROZEN_H
#define BERNIE_DRAW_FROZEN_H

#include <SDL.h>
#include <stdint.h>

#include "render/frost.h"

void draw_frozen(SDL_Renderer *renderer, SDL_Rect box, float amount, uint32_t seed, float time);

#endif /* BERNIE_DRAW_FROZEN_H */
