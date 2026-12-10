/*
 * level_sky.[ch] - What makes a level Aurora Ridge: the open sky.
 *
 * There is no ground, no hazard and no tile: the map is empty and as wide as every level (SKY_LENGTH_COLS), the plane starts at its left
 * (spawn is the plane's middle here, not feet) and a finish gate stands SKY_GOAL_FROM_END_COLS from its end. What is in the sky besides the
 * plane (the foes, and later whatever the stage brings) is made from streams of its own so that it never reshuffles anything else; today
 * there is nothing: the user asked for the way it flies first ("let's first get these mechanics down, then we'll work out the rest").
 */
#ifndef BERNIE_LEVEL_SKY_H
#define BERNIE_LEVEL_SKY_H

#include "world/levelgen.h"

/* Turns the (empty) `level` into the sky: where the plane starts and where the gate is. */
void carve_sky(Level *level, const LevelParams *p);

#endif /* BERNIE_LEVEL_SKY_H */
