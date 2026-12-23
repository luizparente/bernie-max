/*
 * draw_crows.[ch] - Reindeer Stables' Horseshoe Crows: a glossy black crow with a blue-violet sheen, a scruffy chest, a cocky stare (a pale ringed eye under a lowered brow), a heavy grey beak and an iron horseshoe in its
 *   talons; perched with a slow head tilt, fluffed up in a spiky ruff for the warning, with its wings beating as it flies. The horseshoe it lets go spins as it falls (draw_crow_shoe). Painted per pixel from parts
 *   (render/part_shapes.h), lit from the upper right. The creature itself goes ice-blue when frozen.
 */
#ifndef BERNIE_DRAW_CROWS_H
#define BERNIE_DRAW_CROWS_H

#include <SDL.h>

#include "npc/crow.h"
#include "render/sprites.h"
#include "world/game.h"

/* One crow with the middle of its feet (perched) at screen pixel (sx, sy): its box centred there. */
void draw_crow_at(SDL_Renderer *renderer, const Crow *crow, int sx, int sy);

/* A falling horseshoe at its middle (sx, sy), turned `spin` radians. */
void draw_crow_shoe(SDL_Renderer *renderer, int sx, int sy, float spin);

/* What one of them lets fall: a horseshoe in the stables, a little skull in the cemetery. */
typedef void (*CrowDrop)(SDL_Renderer *renderer, int sx, int sy, float spin);

/* A whole field of them. */
void draw_crow_field(SDL_Renderer *renderer, const CrowField *field, int origin_x, int view_w, CrowDrop drop);

void draw_crows(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CROWS_H */
