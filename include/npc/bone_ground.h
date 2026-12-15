/*
 * bone_ground.[ch] - Where the pass's skeletons may stand: the spots the three of them share (the wanderer, the swordsman and the archer).
 *
 * A walker needs three columns of flat, firm floor (ground, ice or rock: never a crumbling ledge, a bridge or a present) with some open air over it. An archer needs the
 * top of a rocky ledge (bricks), flat for ARCHER_PERCH_COLS, with open air over it. No SDL.
 */
#ifndef BERNIE_BONE_GROUND_H
#define BERNIE_BONE_GROUND_H

#include <stdbool.h>

#include "world/tilemap.h"

/* The row of the first firm solid tile down `col` (ground, ice or rock), or -1; `brick` says whether it is rock. */
int bone_top_row(const TileMap *map, int col, bool *brick);

/* Flat firm floor three tiles wide with `air_rows` of open air over it, around `col`: its surface row in `row`. */
bool bone_walk_spot(const TileMap *map, int col, int air_rows, int *row);

/* The top of a ledge of rock ARCHER_PERCH_COLS wide with ARCHER_AIR_ROWS of open air over it, around `col`. */
bool bone_perch_spot(const TileMap *map, int col, int *row);

#endif /* BERNIE_BONE_GROUND_H */
