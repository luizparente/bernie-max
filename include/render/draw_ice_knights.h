/*
 * draw_ice_knights.[ch] - The Snow Fort's Ice Knights: faceted ice armour, a plumed helm with glowing eye slits, a tower shield with the Baron's gold sugar plum, a lance and frost mist leaking from the joints. Hand-pixelled (render/knight_art.h) in five frames and a cracked twin of each; reeling after a first blow.
 */
#ifndef BERNIE_DRAW_ICE_KNIGHTS_H
#define BERNIE_DRAW_ICE_KNIGHTS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

#include "npc/ice_knight.h"

/* One knight with its feet at screen pixel (sx, sy). The box is KNIGHT_RADIUS (tuning.h) either side of its middle; border-tested. */
void draw_ice_knight_at(SDL_Renderer *renderer, const IceKnight *knight, int sx, int sy);

void draw_ice_knights(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_ICE_KNIGHTS_H */
