/*
 * game_thing_blows.[ch] - The blows of EVERY weapon, for what is not a creature but answers to a blow (the user, 2026-12-23: "ALL items must also engage with items like breakable walls
 * and blocks, levers, and... santa's cage"). Every lever, valve wheel, switch, cage and breakable ornament is struck through here, never through a list of weapons of its own, so a new
 * weapon or a new lever is covered by construction. On top of game_blows.h (the fist, hers, a somersault, the boomerang, what the lantern's slot casts or rings) it adds what a creature
 * gets by other roads: the Icy Sword's blade (it freezes creatures instead), a thrown cane or snowball (spent on what it hits) and the Chrono Pocket Watch's ring (it holds creatures
 * instead). Walls, blocks and captives are game_breaks.h.
 */
#ifndef BERNIE_GAME_THING_BLOWS_H
#define BERNIE_GAME_THING_BLOWS_H

#include "world/game_blows.h"

/* A lever, a valve, a switch, a cage, an ornament: whatever he holds works it. */
void game_strike_things(Game *game, BlowStrike strike, void *field);

/* A thing that moves at him (rolling cargo, a catapult): the same, but for the watch, whose ring stops it as it stops a creature. */
void game_strike_machines(Game *game, BlowStrike strike, void *field);

#endif /* BERNIE_GAME_THING_BLOWS_H */
