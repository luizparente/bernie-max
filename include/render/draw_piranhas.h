/*
 * draw_piranhas.[ch] - Arctic Falls' Icefang Piranhas: a silver-blue fish with a dark back, a big red eye and a mouth of icicle teeth, its nose following the arc of its leap; before it leaps a shadow
 * swims under the water and rings of ripple spread on the surface (the warning). Painted per pixel from parts (render/part_shapes.h) so it can be flung and tumble; the fish itself goes ice-blue when
 * frozen (render/frost.h). The box is PIRANHA_RADIUS pixels either side of its middle (border-tested).
 */
#ifndef BERNIE_DRAW_PIRANHAS_H
#define BERNIE_DRAW_PIRANHAS_H

#include <SDL.h>

#include "npc/piranha.h"
#include "render/sprites.h"
#include "world/game.h"

/* One piranha with its box's bottom at screen pixel (sx, sy). */
void draw_piranha_at(SDL_Renderer *renderer, const Piranha *piranha, int sx, int sy);

/* The shadow and the ripple of one that is about to leap, on the water at screen (sx, sy). */
void draw_piranha_ripple(SDL_Renderer *renderer, const Piranha *piranha, int sx, int sy);

void draw_piranhas(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_PIRANHAS_H */
