/*
 * mine_light.[ch] - What lights Abandoned Mine: the one answer the darkness (render/draw_mine_darkness.c) and the rules read.
 *
 * The whole stage is dark. He sees a short way round him (MINE_LIGHT_RADIUS_PX, a bright middle and a dithered falloff); once he has pulled the Miner's Torch from its bracket the radius is
 * MINE_TORCH_LIGHT_RADIUS_PX for the rest of the stage, growing to it over a moment (`Mine.light_radius`). Every lamp makes a pool; the cart's headlamp throws one ahead of him while he rides;
 * a fireball, a burning patch of the torch's fire, and his sister each carry a little of their own. This lists them, in world pixels, for one tick. No SDL.
 */
#ifndef BERNIE_MINE_LIGHT_H
#define BERNIE_MINE_LIGHT_H

#include <stdbool.h>

#include "world/game.h"

typedef struct MineLight {
    float x;                /* the middle, world px */
    float y;
    float radius;           /* the edge of the light */
    float core;             /* the share of the radius that is full strength (0..1) */
    float strength;         /* 0..1: how much of the dark it cuts (a flickering lamp is a little under 1) */
} MineLight;

/* Where the light radius is going: MINE_LIGHT_RADIUS_PX, or the torch's once he has found it. */
float mine_light_target(const Game *game);

/* Lists the lights of this moment (at most `max`), at `time` seconds (the lamps flicker); returns how many. Nothing outside the mine. */
int mine_lights(const Game *game, float time, MineLight *out, int max);

#endif /* BERNIE_MINE_LIGHT_H */
