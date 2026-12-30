/*
 * player_hands.[ch] - What is in his hand: one thing at most, a stage item (items/stage_item.h) or a candy cane.
 *
 * Taking an item leaves nothing behind (the user, 2026-12-29: "he will not leave his old item on the ground anymore"):
 * the one he held goes in his bag, which is the game's to keep (Game.items_found), and the new one is in his hand. Only
 * a candy cane, which has no place in the bag, is stuck back in the ground where the other thing stood, with its wear.
 */
#ifndef BERNIE_PLAYER_HANDS_H
#define BERNIE_PLAYER_HANDS_H

#include "items/stage_item.h"
#include "player/player.h"

/*
 * Ducking in front of an item (a cane, the golden boomerang, one of the lantern's kind) takes it. The nearer one if he
 * is in front of two. Once per duck (`pickup_lock`): the cane he has just put down is right there under him.
 */
void player_try_pick_up(Player *player, const Input *input, CaneField *canes,
                        BoomerangPickup *item, FireLanternPickup *lantern);

/* The stage item in his hand (the boomerang is in it while it flies, unless he has taken up something else meanwhile). */
StageItem player_item(const Player *player);

/* The hits left in the cane in his hand (the Icy Sword's are ICY_SWORD_HITS): wielded, or taken up and being wound back for a throw. 0 for none. */
int player_cane_hits(const Player *player);

/*
 * Makes `item` the thing in his hand, whatever was in it before: an action under way with that one (a throw, a charge,
 * a glide) ends, and a candy cane is gone (whoever calls puts it somewhere). A boomerang in the air flies on and comes
 * home to his bag.
 */
void player_hold_item(Player *player, StageItem item);

/* Which one of the lantern's kind lies there (or did). */
StageItem player_item_lying(const FireLanternPickup *lantern);

#endif /* BERNIE_PLAYER_HANDS_H */
