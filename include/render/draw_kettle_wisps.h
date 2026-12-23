/*
 * draw_kettle_wisps.[ch] - The Hot Springs' Kettle Wisps: hand-shaded frames (kettle_wisp_art.h), one drawing per pose: the drift (6, the lid bobbing), the rising whistle (3: the lid lifts,
 * the foot glows red then orange, the eyes flare: the warning), the burst (5), and reeling with its lid flown open (2). Painted through the shape canvas (flung and frozen like every creature).
 * The box is WISP_RADIUS px (border-tested). The cone of steam it throws (layered and dithered, hot_puff.h) and the wisp of steam it floats on are painters of their own.
 */
#ifndef BERNIE_DRAW_KETTLE_WISPS_H
#define BERNIE_DRAW_KETTLE_WISPS_H

#include <SDL.h>

#include "npc/kettle_wisp.h"
#include "render/sprites.h"
#include "world/game.h"


/* One wisp whose body box stands on screen pixel (sx, sy) (it floats: that is its box's underside, not a floor). */
void draw_kettle_wisp_at(SDL_Renderer *renderer, const KettleWisp *wisp, int sx, int sy);

void draw_kettle_wisps(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

/* The steam under each and the cone of each one bursting: drawn after them. */
void draw_kettle_wisp_steam(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_KETTLE_WISPS_H */
