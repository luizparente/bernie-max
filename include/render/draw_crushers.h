/*
 * draw_crushers.[ch] - Gingerbread Village's Candy Cane Crushers: a giant red-and-white striped cane taller than Bernie, standing on its point, the crook of its
 * hook over to the way it faces, a stern face on the shaft (two cross eyes and a toothy zigzag grimace), its stripes running diagonally and its light at the
 * upper right. It squashes down on its point as it crouches, springs up long and thin, flashes white when it is hit and is encased in crystal when it is
 * frozen (draw_frozen.h). Also the shockwaves its landings send along the street: low arcs of icing sugar that thin out as they run. Painted per pixel from
 * crusher_pose, with an outline round the whole.
 */
#ifndef BERNIE_DRAW_CRUSHERS_H
#define BERNIE_DRAW_CRUSHERS_H

#include "render/sprites.h"
#include "world/game.h"

/* How far from its feet-middle the painter can reach: the box a border test checks (the stretched shaft, the crook at its widest, the outline). */
#define CRUSHER_REACH_X  20
#define CRUSHER_REACH_UP 50

/* One crusher with its feet-middle at screen pixel (sx, sy). */
void draw_crusher_at(SDL_Renderer *renderer, const Crusher *crusher, int sx, int sy);

void draw_crushers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CRUSHERS_H */
