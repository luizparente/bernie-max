/*
 * sfx_room_shift.[ch] - The sound of coming into another room of the house.
 */
#ifndef BERNIE_SFX_ROOM_SHIFT_H
#define BERNIE_SFX_ROOM_SHIFT_H

#include "sound/sfx.h"

/* A room he has just come into (game->room_entries went up): one "whoosh-bip", at the middle of the screen. */
void sfx_observe_room_shift(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_ROOM_SHIFT_H */
