/*
 * draw_golems.[ch] - Abandoned Mine's Stone Golems: a hulking figure of cracked rock, a squat head under a crest of rock shards with a heavy brow and two slits of gold for eyes, boulder shoulders, thick arms ending in knuckled boulder fists, stout legs with boulder knees, with a faceted jewel of gold in its chest (the weak point) and veins of GOLD
 *   running through the cracks (they breathe slowly as it walks, and PULSE brighter and faster as it winds up a slam: the weak point). The arms rise over its head to slam and come down to the floor. Painted
 *   per pixel from parts (render/part_shapes.h). The creature itself goes ice-blue when frozen (render/frost.h). The shockwave along the floor is drawn by draw_golem_shock.
 */
#ifndef BERNIE_DRAW_GOLEMS_H
#define BERNIE_DRAW_GOLEMS_H

#include <SDL.h>

#include "npc/golem.h"
#include "render/sprites.h"
#include "world/game.h"

/* The box the golem is painted in: this many pixels either side of its middle (the farthest pixel of any pose, outline included, plus 2: border-tested). */
#define GOLEM_RADIUS 31

/* One golem with its feet at screen pixel (sx, sy). */
void draw_golem_at(SDL_Renderer *renderer, const Golem *golem, int sx, int sy);

void draw_golems(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_GOLEMS_H */
