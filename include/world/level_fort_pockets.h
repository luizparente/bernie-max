/*
 * level_fort_pockets.[ch] - The Snow Fort's hidden coin pockets (the brief: "snow-brick walls with cracked sections hiding rooms and shortcuts", "coins behind cracked walls"): a low block of snow
 * brick standing on the floor with a hollow in it, shut by a wall of CRACKED brick (one column, two rows) (TILE_CRACKED) that no fist breaks and only the Holly Shield's dash does (world/game_cracked.h). Inside, a floor
 * to stand on and two gift boxes full of coins. One pocket in each of three windows of the level, all after the rack where he finds the shield, so every one can be opened with it:
 * the rest of the courtyard, the Battlement Run and the Keep's inner ward. A pocket stands only on floor that is level for its whole width and the two columns he runs up over, and a one-row step stands before it so that a player who has no shield can still climb over the roof (three rows: a jump from the floor alone only just reaches it). No SDL.
 */
#ifndef BERNIE_LEVEL_FORT_POCKETS_H
#define BERNIE_LEVEL_FORT_POCKETS_H

#include <stdint.h>

#include "world/levelgen.h"

#define FORT_POCKET_COLS 6      /* the block's width... */
#define FORT_POCKET_ROWS 3      /* ...and height: a roof row and the two rows of the hollow */

/* Lays up to FORT_COIN_POCKETS of them (from a stream of its own); how many stood. Each one's first column is written to `cols` (room for FORT_COIN_POCKETS) when it is not NULL. */
int fort_pockets_place(Level *level, uint32_t seed, int *cols);

#endif /* BERNIE_LEVEL_FORT_POCKETS_H */
