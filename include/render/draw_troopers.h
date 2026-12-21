/*
 * draw_troopers.[ch] - Arctic Falls' Frost Penguin Troopers: the forest penguin's navy coat, red eyes and orange beak under a dented olive tin helmet capped with snow. Hand-pixelled frames (trooper_art.h),
 * one drawing per pose and none stretched: it waddles on two steps, crouches in a wind-up (the warning), lies on its belly to slide (the snow it throws up is fx_troopers.c's) and stands dizzy with
 * yellow stars circling its helmet. Painted through the shape canvas, so it can be flung and tumble; the creature itself goes ice-blue when frozen (render/frost.h). The box is TROOPER_RADIUS pixels
 * either side of its middle (border-tested).
 */
#ifndef BERNIE_DRAW_TROOPERS_H
#define BERNIE_DRAW_TROOPERS_H

#include <SDL.h>

#include "npc/trooper.h"
#include "render/sprites.h"
#include "world/game.h"

/* One trooper with its feet at screen pixel (sx, sy). */
void draw_trooper_at(SDL_Renderer *renderer, const Trooper *trooper, int sx, int sy);

void draw_troopers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_TROOPERS_H */
