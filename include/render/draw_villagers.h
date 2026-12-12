/*
 * draw_villagers.[ch] - The gingerbread folk of Gingerbread Village. Frozen, one stands in a block of pale blue icing (its cookie colours washed out behind the glassy sugar,
 * its raisin eyes wide, a glint on the block); when the swirl hits, cracks run through the icing; set free, it is a cheerful gingerbread person in a scarf (one of four
 * colours), arms up, hopping for joy now and then. Lit from the upper right, a dark outline round the figure, painted per pixel like the other creatures.
 */
#ifndef BERNIE_DRAW_VILLAGERS_H
#define BERNIE_DRAW_VILLAGERS_H

#include "render/sprites.h"
#include "world/game.h"

/* How far from its feet-middle the painter can reach: the box a border test checks (the block, the raised arms, a hop, the outline). */
#define VILLAGER_REACH_X  11
#define VILLAGER_REACH_UP 34

/* One villager with its feet-middle at screen pixel (sx, sy). */
void draw_villager_at(SDL_Renderer *renderer, const Villager *villager, int sx, int sy, float time);

void draw_villagers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_VILLAGERS_H */
