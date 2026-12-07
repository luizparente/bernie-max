/*
 * player_climb.[ch] - Ladders: mounting, climbing, stepping off at the top and
 *   letting go.
 */
#ifndef BERNIE_PLAYER_CLIMB_H
#define BERNIE_PLAYER_CLIMB_H

#include "player/player.h"

/*
 * One tick on a ladder. Returns true when the tick is used up (he is, or has
 * just landed from, climbing); false when he is not on one, or has just let go
 * with a hop or a jump and the rest of the tick runs as ever.
 */
bool player_update_climb(Player *player, const Input *input,
                         const TileMap *map);

#endif /* BERNIE_PLAYER_CLIMB_H */
