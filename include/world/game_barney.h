/*
 * game_barney.[ch] - Barney and the world (see npc/barney.h).
 *
 * In a game that has not found him, one of the Snow Fort's five cells is his (`Fort.barney_cell`, marked by the carry as Claire's meeting is, so a level that is only built to be tested
 * has five pups). When it breaks he is out: the two talk (game_barney_talk.h), and he is Bernie's for good. `Carry.barney` takes him from level to level, room to room, and the save file
 * keeps him between sessions; the Snow Fort then holds five pups.
 *
 * The biplane has one seat and the sledge two: there he is not seen, and he is beside Bernie again in the next stage. In Santa's sleigh he has a place.
 */
#ifndef BERNIE_GAME_BARNEY_H
#define BERNIE_GAME_BARNEY_H

#include "world/game.h"

/* Marks the cell that is his, in a Snow Fort. */
void game_hide_barney(Game *game);

/* He is with Bernie, beside him wherever he stands: called with Bernie placed. */
void game_bring_barney(Game *game);

/* Called after the captives have moved: his cell has just broken, and he is out. */
void game_free_barney(Game *game);

/* One tick. */
void game_update_barney(Game *game);

/* He takes the coins he touches, into Bernie's money: called each tick after the coins have moved. */
void game_barney_take_coins(Game *game);

/* His hop into Santa's sleigh, `u` (0..1) of the way, and his place in it after. */
void game_barney_board(Game *game, float u);

#endif /* BERNIE_GAME_BARNEY_H */
