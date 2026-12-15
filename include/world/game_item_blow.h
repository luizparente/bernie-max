/*
 * game_item_blow.[ch] - The blow of what is in his hand in the lantern's slot: the Clockwork Yo-Yo's box, or the Winter Staff's ring. Every creature,
 * valve and cage asks `game_item_blow` and, when it landed, says `game_item_landed`, so a new thing in that hand is handled by every one of them at once.
 */
#ifndef BERNIE_GAME_ITEM_BLOW_H
#define BERNIE_GAME_ITEM_BLOW_H

#include <stdbool.h>

#include "world/game.h"

/* Is the thing in his hand striking now? Gives its box and the way it flings what it hits. */
bool game_item_blow(const Game *game, Rect *box, int *dir);

/* A rule whose creature the blow has just struck says so: the item's own hit sound plays. */
void game_item_landed(Game *game);

#endif /* BERNIE_GAME_ITEM_BLOW_H */
