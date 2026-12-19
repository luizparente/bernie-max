/*
 * sfx_listing.[ch] - The ship's list: the groan before the ice shifts, and the lurch.
 */
#include "sound/sfx_listing.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_listing(Sfx *sfx, const Game *game)
{
    const Listing *listing = &game->wreck.listing;
    if (!game->wreck.present) {
        return;
    }
    const float x = sfx_player_x(game);
    if (listing->events & LISTING_EVENT_CREAK) {
        sfx_emit(sfx, game, SOUND_LIST_CREAK, x, SPREAD);
    }
    if (listing->events & LISTING_EVENT_SHIFT) {
        sfx_emit(sfx, game, SOUND_LIST_SHIFT, x, SPREAD);
    }
}
