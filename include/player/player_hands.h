/*
 * player_hands.[ch] - What is in his hand: one item at most, taken or swapped
 *   by ducking in front of one.
 */
#ifndef BERNIE_PLAYER_HANDS_H
#define BERNIE_PLAYER_HANDS_H

#include "player/player.h"

/*
 * Ducking in front of an item takes it, swapping it for the one in his hand.
 * The nearer one if he is in front of two. Once per duck (`pickup_lock`): the
 * item he has just put down is right there under him.
 */
void player_try_pick_up(Player *player, const Input *input, CaneField *canes,
                        BoomerangPickup *item);

#endif /* BERNIE_PLAYER_HANDS_H */
