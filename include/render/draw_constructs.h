/*
 * draw_constructs.[ch] - The village's gumdrop springs and rock-candy spikes, painted per pixel in the village's candy colours and lit from the upper right like the rest.
 * A spring is a coil of red and cream candy stripes under a sugared gumdrop cap (mint-green for the low one, candy red for the high one), squashing flat when it throws him.
 * A spike is a cluster of rock-candy crystals (pink, blue or mint) with a glint on each point.
 */
#ifndef BERNIE_DRAW_CONSTRUCTS_H
#define BERNIE_DRAW_CONSTRUCTS_H

#include "render/sprites.h"
#include "world/game.h"

/* How far the painters reach from the spring's feet-middle / from the spike cluster's feet (outline included): what a border test checks. */
#define SPRING_REACH_X  10
#define SPRING_REACH_UP 16
#define SPIKE_REACH_UP  14

void draw_spring_at(SDL_Renderer *renderer, const Spring *spring, int sx, int sy);

/* A cluster `tiles` wide whose left foot is at screen pixel (sx, sy). */
void draw_spike_at(SDL_Renderer *renderer, const Spike *spike, int sx, int sy);

void draw_constructs(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_CONSTRUCTS_H */
