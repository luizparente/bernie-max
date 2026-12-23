/*
 * draw_tank_meter.[ch] - What the Cannon Tank fight tells him (the user, 2026-12-23, after the Witch's: "make sure to also have it in the previous boss"): the boss bar
 * (draw_boss_meter.h) with a pip for every blow its core still takes, grouped by phase, and whether the core is open.
 */
#ifndef BERNIE_DRAW_TANK_METER_H
#define BERNIE_DRAW_TANK_METER_H

#include <SDL.h>

#include "world/game.h"

/* Only while the tank is awake and fighting. */
void draw_tank_meter(SDL_Renderer *renderer, const Game *game, int view_w, float time);

#endif /* BERNIE_DRAW_TANK_METER_H */
