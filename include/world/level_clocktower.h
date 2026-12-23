/*
 * level_clocktower.[ch] - The Clocktower's level, the whole of it from a seed: the Clock Gate Foyer (great pendulums, the first sentries), the Gear Hall (wheels, rails and racks
 * over the gaps, the watch on its hub at the far end), the Pendulum Shaft (towers climbed within the one screen, with pendulums and chain lifts between them), the Escapement Room
 * (an optional chamber behind a brass panel, the clock-mice in it and a hidden room behind them) and the Bell Chamber (the sweeping clock hands, the climb to the belfry, the bell).
 * Its own random streams; no other stage's level changes. Every gap is a jump he can make and every rise two rows at most: the moving works are the richer way, never the only one.
 */
#ifndef BERNIE_LEVEL_CLOCKTOWER_H
#define BERNIE_LEVEL_CLOCKTOWER_H

#include "world/levelgen.h"

/* Lays the whole level into `level` (its map already allocated and empty): tiles, spawn, goal and everything in it. */
void carve_clocktower(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_CLOCKTOWER_H */
