/*
 * game_claire.[ch] - Claire and the world (see npc/claire.h): she joins Bernie at the start of the Elf Workshop and goes along.
 *
 * She is found at the start of the Elf Workshop and is then his companion for good: in every stage, back in the earlier ones too, and in the house (the user, 2026-12-13: "she becomes
 * a companion forever"). `Carry.claire` takes her from level to level and the save file keeps her between sessions; there is nowhere she waits behind.
 *
 * Each tick, after Bernie has moved: the CPU looks round (where he is, whether a creature is within reach on either side), decides her buttons, and her body is stepped by the
 * very same `player_update` as his. Her fist strikes the workshop's creatures like his does (game_claire_fist, one line in each creature's file); nothing hurts her.
 * To give her a controller one day, pass her pad to game_update_claire (and set her `control` to CLAIRE_PLAYER): the CPU is then not asked.
 */
#ifndef BERNIE_GAME_CLAIRE_H
#define BERNIE_GAME_CLAIRE_H

#include "world/game.h"

/* A new run of the level: she stands beside him if this level is where he finds her (the Elf Workshop), else she is not there until the carry brings her (carry.h). Called with Bernie placed. */
void game_place_claire(Game *game);

/* She is with him from now on: here (present, in this level), standing beside him wherever he stands. Called again when he is set down somewhere else (a room, a door). */
void game_bring_claire(Game *game);

/* One tick. `her_pad` is a held-buttons mask for her when a person plays her (CLAIRE_PLAYER); ignored while the CPU plays her. */
void game_update_claire(Game *game, uint32_t her_pad);

/* She takes the coins she touches, into his money: called each tick after the coins have moved. */
void game_claire_take_coins(Game *game);

/* Her fist, while a blow of hers is live (`dir`, which may be NULL, is the way she faces). False when she is not there or not punching. */
bool game_claire_fist(const Game *game, Rect *fist, int *dir);

/* Does a creature of the workshop touch `zone`? (what her CPU looks for: the toys she can punch) */
bool game_claire_foe_in(const Game *game, Rect zone);

#endif /* BERNIE_GAME_CLAIRE_H */
