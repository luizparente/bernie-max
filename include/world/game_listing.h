/*
 * game_listing.[ch] - The ship's list: its clock runs (the creak, the shifts that steepen it) and the creatures on the ice and the cannonballs feel it (a scuttler slides, a ball's flight bends).
 * Bernie and Claire do NOT: the user (2026-12-18) had the push that sent him back taken out of this stage. Nothing outside the Icebound Wreck.
 */
#ifndef BERNIE_GAME_LISTING_H
#define BERNIE_GAME_LISTING_H

#include "world/game.h"

/* One tick: the list's own clock. */
void game_update_listing(Game *game);

#endif /* BERNIE_GAME_LISTING_H */
