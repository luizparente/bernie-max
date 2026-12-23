/*
 * game_stage_clear.[ch] - Finishing a stage chosen from the map.
 *
 * Touching the goal pole in a single-stage game (game_init_stage) does not build
 * another level. It starts a countdown instead: Bernie's hands are taken off the
 * controls, he stops and hops for joy now and then, the penguins and snowmen
 * can no longer hurt him and a fall cannot happen, while the rest of the world
 * carries on. When the countdown reaches STAGE_CLEAR_SECONDS the caller (main.c)
 * takes the game back to the map; the game itself just keeps counting.
 */
#ifndef BERNIE_GAME_STAGE_CLEAR_H
#define BERNIE_GAME_STAGE_CLEAR_H

#include <stdbool.h>

#include "core/input.h"
#include "world/game.h"

/* Starts the finish (once: later calls change nothing). */
void game_finish_stage(Game *game);

/* The stage is won and over at once: no hops, no fanfare (the game's last words have been read). */
void game_end_stage_now(Game *game);

/* True from the tick he touched the pole. */
bool game_stage_cleared(const Game *game);

/* True once the finish has lasted STAGE_CLEAR_SECONDS: time to leave. */
bool game_stage_over(const Game *game);

/* 0 (clear) .. 1 (black): the fade out at the end of the finish. */
float game_stage_fade(const Game *game);

/* The buttons his hands press during the finish: none, but a short hop now and then. */
Input game_clear_input(const Game *game);

#endif /* BERNIE_GAME_STAGE_CLEAR_H */
