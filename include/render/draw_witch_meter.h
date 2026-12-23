/*
 * draw_witch_meter.[ch] - What the Witch fight tells him (the user, 2026-12-22: "it's also not clear where I have to hit the witch"): the boss bar (draw_boss_meter.h) with a pip for
 * every blow it still takes to beat her, grouped by round, and whether her magic is up or down.
 */
#ifndef BERNIE_DRAW_WITCH_METER_H
#define BERNIE_DRAW_WITCH_METER_H

#include <SDL.h>

#include "world/game.h"

/* Nothing outside the two fights. `view_w` is the screen's; `time` blinks it. */
void draw_witch_meter(SDL_Renderer *renderer, const Game *game, int view_w, float time);

#endif /* BERNIE_DRAW_WITCH_METER_H */
