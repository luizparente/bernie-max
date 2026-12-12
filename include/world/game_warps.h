/*
 * game_warps.[ch] - The Elf Workshop's toy-chute warps and the world: pressing Down while standing in the middle of a pipe's top (or over the loft's flush mouth) drops him in: the fade (housewalk.h, the
 * one transition) takes him, and at its darkest `game_warp_arrive` puts him on top of the pair's exit pipe in a spray of coins.
 */
#ifndef BERNIE_GAME_WARPS_H
#define BERNIE_GAME_WARPS_H

#include "world/game.h"

void game_update_warps(Game *game);

/* Called by the fade at its darkest: puts him on the exit of the warp he dropped into and sprays coins out of it. False when he has dropped into none. */
bool game_warp_arrive(Game *game);

#endif /* BERNIE_GAME_WARPS_H */
