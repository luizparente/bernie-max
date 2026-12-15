/*
 * draw_archers.[ch] - Blizzard Pass's Bone Archers: a hooded skeleton on a ledge with a bow, whose eye sockets glow teal for the half second it draws, and the arrows in flight and stuck in
 * the snow. Painted per pixel (skeleton_parts.h).
 */
#ifndef BERNIE_DRAW_ARCHERS_H
#define BERNIE_DRAW_ARCHERS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* One archer with its feet at screen (sx, sy). */
void draw_archer_at(SDL_Renderer *renderer, const Archer *archer, int sx, int sy);

/* One arrow: its head at screen (sx, sy), flying along (vx, vy); and one stuck in the snow, at an angle. */
void draw_arrow_at(SDL_Renderer *renderer, int sx, int sy, float vx, float vy);

void draw_archers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_ARCHERS_H */
