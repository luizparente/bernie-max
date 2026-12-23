/*
 * game_dark_hole.[ch] - The way out of the Snow Queen's Halls (the user, 2026-12-22: "the end of Snow Queen's Halls has a dark hole that Bernie and Claire fall into"): past the pole the two walk on
 * a few steps, the floor cracks under them and gives way, and they drop into the dark, down to the catacombs. Everything follows from the finish's own clock: nothing new is kept.
 */
#ifndef BERNIE_GAME_DARK_HOLE_H
#define BERNIE_GAME_DARK_HOLE_H

#include <stdbool.h>

#include "world/game.h"

/* The stage ends this way (the Halls, chosen as a single stage). */
bool game_ends_in_dark_hole(const Game *game);

/* Seconds since the pole was touched, or a negative number while the hole has nothing to show. */
float game_dark_hole_time(const Game *game);

/* The hole's left edge and width in pixels (whole tiles, just past the pole). */
void game_dark_hole_span(const Game *game, float *x, float *w);

/* True on the one tick the floor first cracks, and on the one it gives way. */
bool game_dark_hole_just_cracked(const Game *game);
bool game_dark_hole_just_broke(const Game *game);

/* Moves the two of them, and takes the floor away. */
void game_update_dark_hole(Game *game);

#endif /* BERNIE_GAME_DARK_HOLE_H */
