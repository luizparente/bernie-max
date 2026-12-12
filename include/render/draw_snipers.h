/*
 * draw_snipers.[ch] - Gingerbread Village's Icing Snipers: a gingerbread soldier in a red shako with white-icing piping, raisin eyes and an icing
 * bag for a gun, which kicks back at every shot; a struck one is thrown away spinning (tumble.h); a frozen one is encased in crystal (draw_frozen.h). Also the
 * blobs of icing in the air (a glossy white glob with a trail) and the sticky patches they leave (a puddle with a rim and a few bubbles). Painted per
 * pixel from sniper_pose, with an outline round every part, in the forest's own palette of warm browns and cream.
 */
#ifndef BERNIE_DRAW_SNIPERS_H
#define BERNIE_DRAW_SNIPERS_H

#include "render/sprites.h"
#include "world/game.h"

/* How far from its feet-middle the soldier's painter can reach: the box a border test checks (the shako, the bag's tip at the full kick, the outline). */
#define SNIPER_REACH_X  14
#define SNIPER_REACH_UP 26

/* One soldier with its feet-middle at screen pixel (sx, sy). */
void draw_sniper_at(SDL_Renderer *renderer, const Sniper *sniper, int sx, int sy);

void draw_snipers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_SNIPERS_H */
