/*
 * game_witch.[ch] - The witch at the very end of Aurora Ridge (witch.h): when the screen's right edge comes WITCH_LEAD_PX before the finish gate she sets
 * off, once, and flies her pass whatever else happens (the gate crossed, the plane knocked out of the sky). She touches nothing.
 */
#ifndef BERNIE_GAME_WITCH_H
#define BERNIE_GAME_WITCH_H

#include "world/game.h"

/* One tick: starts her when the screen has come to her place, and flies her. */
void game_update_witch(Game *game);

#endif /* BERNIE_GAME_WITCH_H */
