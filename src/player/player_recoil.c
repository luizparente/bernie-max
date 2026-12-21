/*
 * player_recoil.c - The bounce off a creature he has struck (see player_recoil.h).
 */
#include "player/player_recoil.h"

#include <stddef.h>

#include "core/tuning.h"

void player_recoil_from_blow(Player *player)
{
    if (player == NULL) {
        return;
    }
    player->blow_landed = true;                 /* heard even on a ladder, where he is not moved */
    if (player->climbing) {
        return;
    }
    const float back = player->facing == FACING_RIGHT ? -1.0f : 1.0f;
    player->body.vel.y = -BLOW_RECOIL_HOP;
    player->body.vel.x += back * BLOW_RECOIL_BACK;
}
