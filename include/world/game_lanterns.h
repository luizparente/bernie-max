/*
 * game_lanterns.[ch] - The items of the lantern's kind that lie in a level: the stage's own (Game.lantern_item) and the one he brought from another stage and lost here (Game.lost_item).
 *
 * There was one place for both, so a fall with a brought item in his hand put that item where the stage's own was kept, and the stage's own was never seen again (the user, 2026-12-23: "the
 * new stage's item never appears"). There are never more than two of them, one of them in his hand or both on the ground, so two places are enough and one is always free for what he holds.
 */
#ifndef BERNIE_GAME_LANTERNS_H
#define BERNIE_GAME_LANTERNS_H

#include "world/game.h"

#define GAME_LANTERNS 2

/* Each of the two places (0: the stage's own), whether something lies there or not. */
const FireLanternPickup *game_lantern_place(const Game *game, int i);

/* The place that is free, for what he holds. */
FireLanternPickup *game_lantern_free(Game *game);

/* The place his hand deals with this tick: the item he would take by ducking here, or else the free one (what he holds goes there when he takes a cane or the boomerang instead). */
FireLanternPickup *game_lantern_for_hand(Game *game);

#endif /* BERNIE_GAME_LANTERNS_H */
