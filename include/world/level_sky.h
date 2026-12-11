/*
 * level_sky.[ch] - What makes a level Aurora Ridge: the open sky.
 *
 * There is no ground, no hazard and no tile: the map is empty and as wide as every level (SKY_LENGTH_COLS), the plane starts at its left
 * (spawn is the plane's middle here, not feet) and a finish gate stands SKY_GOAL_FROM_END_COLS from its end. What is in the sky besides the
 * plane is made from streams of its own so that it never reshuffles anything else: the evil birds (bird.h), BIRD_START_MARGIN_COLS in from
 * the start to BIRD_END_MARGIN_COLS before the gate. The witch at the very end is not placed (she follows the screen: game_witch.h).
 */
#ifndef BERNIE_LEVEL_SKY_H
#define BERNIE_LEVEL_SKY_H

#include "world/levelgen.h"

/* Turns the (empty) `level` into the sky: where the plane starts and where the gate is, and the birds that come in along it (from `seed`). */
void carve_sky(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_SKY_H */
