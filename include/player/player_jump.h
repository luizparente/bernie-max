/*
 * player_jump.[ch] - Jumping: coyote time, the jump buffer, variable height
 *   and the somersault.
 */
#ifndef BERNIE_PLAYER_JUMP_H
#define BERNIE_PLAYER_JUMP_H

#include "player/player.h"

/*
 * Jump with a short grace period after leaving a ledge (coyote time) and a
 * short memory of an early press (jump buffer). Releasing the button while
 * rising cuts the jump short, giving variable height. A press in the air
 * (after that grace) is the somersault.
 */
void player_update_jump(Player *player, const Input *input, const TileMap *map);

#endif /* BERNIE_PLAYER_JUMP_H */
