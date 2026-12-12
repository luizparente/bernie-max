/*
 * draw_tank.[ch] - The Sugar Plum Baron's Cannon Tank, the village's boss: a plum-purple hull on licorice tracks with gumdrop wheels, a candy-cane barrel, a turret with
 * the Baron himself in a top hat peeking out, and on its back the hatch of the core: shut it is a riveted steel lid, open it glows orange and pink and steams. Lit from the
 * upper right like everything else, with a dark outline round the whole. It rocks as it backs up, leans into its charge, flashes white when the core is hit, shakes and
 * flickers as it blows apart, and is encased in crystal when it is frozen. Also its shells (gumball bombs with a sooty trail) and the syrupy bursts they leave.
 * Painted per pixel from the tank's state, mirrored to the way it faces.
 */
#ifndef BERNIE_DRAW_TANK_H
#define BERNIE_DRAW_TANK_H

#include "render/sprites.h"
#include "world/game.h"

/* How far from its feet-middle the painter can reach: the box a border test checks (the barrel's muzzle, the Baron's hat, the steam, the outline). */
#define TANK_REACH_X  44
#define TANK_REACH_UP 56

/* The tank with its feet-middle at screen pixel (sx, sy). */
void draw_tank_at(SDL_Renderer *renderer, const Tank *tank, int sx, int sy, float time);

void draw_tank(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_TANK_H */
