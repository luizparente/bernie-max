/*
 * game_witch_fight.[ch] - The Witch and Bernie: his blows against her (any blow, a stomp, the Icy Sword), and her tricks against him.
 */
#ifndef BERNIE_GAME_WITCH_FIGHT_H
#define BERNIE_GAME_WITCH_FIGHT_H

#include "world/game.h"

/* One tick of her: she moves, and his blows land. */
void game_update_witch_fight(Game *game);

/* Her hexes, skulls and broom against him: a shove, as from any creature. */
void game_witch_catches_him(Game *game);

#endif /* BERNIE_GAME_WITCH_FIGHT_H */
