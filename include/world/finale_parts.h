/*
 * finale_parts.[ch] - Every part of the ending can be played on its own (the user, 2026-12-22: "every part of what is described here can be played with the make run stage command"):
 * `make stage STAGE=<key>` with one of these keys starts that stage and jumps to the part.
 *
 *   dark-hole       the end of the Snow Queen's Halls, a few steps from the doors
 *   secret-chamber  the catacombs, just before he finds Santa
 *   witch-fight     the fight in the chamber
 *   witch-showdown  the last fight in the Cold Cemetery
 *   sleigh-ride     the ride and the presents
 *   the-end         "The End" and the dedication
 * (the two new stages themselves are `catacombs` and `cold-cemetery`.)
 */
#ifndef BERNIE_FINALE_PARTS_H
#define BERNIE_FINALE_PARTS_H

#include "world/game.h"

/* The key of the stage a part is played in, or NULL when `part` is not one. */
const char *finale_part_stage_key(const char *part);

/* Jumps a game just started in that stage to the part (nothing for any other key). */
void finale_part_apply(Game *game, const char *part);

#endif /* BERNIE_FINALE_PARTS_H */
