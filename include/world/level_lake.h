/*
 * level_lake.[ch] - What makes a level Glimmer Lake: a frozen lake by day.
 *
 * The layout is the forest's generator's, bare: a flat floor and a hazard now and then, and the only hazard is a patch of thin ice
 * (HAZARD_THIN_ICE, see thin_ice.h) whose breaking leaves the holes (the lake has no pits). Here the whole floor is ice he slides on:
 * 100% of the ground (the user, 2026-12-10: "100% of the ground in this level is a frozen lake"), from the spawn to the plane at the
 * finish, flat, with nothing standing on it. The stones and presents float over it in clusters (level_floaters.h, at most
 * LAKE_FLOATER_MAX_PERCENT of the level) and are the only things that do not slide. The creatures (gulls, sealions, penguins) and the Icy Sword
 * are each placed from a stream of their own.
 */
#ifndef BERNIE_LEVEL_LAKE_H
#define BERNIE_LEVEL_LAKE_H

#include "world/levelgen.h"

/* Turns the laid-out `level` into the lake. */
void carve_lake(Level *level, const LevelParams *p, uint32_t seed);

/* Makes the floor of every column of `map` ice (the thin ice stays thin). Returns how many columns it iced. */
int lake_freeze_floor(TileMap *map);

#endif /* BERNIE_LEVEL_LAKE_H */
