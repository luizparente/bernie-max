/*
 * draw_grunts.[ch] - Gingerbread Village's Gumdrop Grunts: a jelly gumdrop in its own colour, dusted with sugar, its shine at the upper right (the game's light),
 * two cross little eyes that look the way it walks, and a squash and stretch that wobbles with every step. Painted per pixel from grunt_pose (the
 * wobble, how flat it is stomped, the ice) so every stage of the squash is clean; a frozen one is encased in crystal (draw_frozen.h).
 */
#ifndef BERNIE_DRAW_GRUNTS_H
#define BERNIE_DRAW_GRUNTS_H

#include "render/sprites.h"
#include "world/game.h"

/* How far from its feet-middle the painter can reach: the box a border test checks (the widest squash, the tallest stretch, the outline). */
#define GRUNT_REACH_X  12
#define GRUNT_REACH_UP 17

/* One grunt with its feet-middle at screen pixel (sx, sy). */
void draw_grunt_at(SDL_Renderer *renderer, const Grunt *grunt, int sx, int sy);

void draw_grunts(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_GRUNTS_H */
