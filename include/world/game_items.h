/*
 * game_items.[ch] - The items he has found (items/stage_item.h), in a game being played.
 *
 * What has once been in his hand is his: every tick the game notes the one he holds. The ITEMS page of the pause menu
 * puts another in his hand, here, wherever he is and whatever he is doing.
 */
#ifndef BERNIE_GAME_ITEMS_H
#define BERNIE_GAME_ITEMS_H

#include "items/stage_item.h"
#include "world/game.h"

/* Notes the item in his hand as found. */
void game_note_items(Game *game);

/*
 * Puts `item` in his hand (STAGE_ITEM_NONE: nothing), if he has found it. The one he held goes in his bag; a candy cane is stuck
 * in the ground beside him, or is let go of when he is in the plane or on the sledge. False, changing nothing, for an item he has not found.
 */
bool game_take_in_hand(Game *game, StageItem item);

#endif /* BERNIE_GAME_ITEMS_H */
