/*
 * game_listing.[ch] - The ship's list: its clock (see game_listing.h).
 */
#include "world/game_listing.h"

void game_update_listing(Game *game)
{
    if (!game->wreck.present) {
        return;
    }
    listing_update(&game->wreck.listing);
}
