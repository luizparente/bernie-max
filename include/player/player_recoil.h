/*
 * player_recoil.[ch] - The bounce off a creature he has just struck (the user's class rule, 2026-12-20: every enemy, past, present and future, makes Bernie bounce when his blow lands, so that every hit gives
 * feedback): a small hop up and a nudge back, as off a stomped enemy. A ladder holds him: no bounce while he climbs. See world/game_recoil.h for the rule that calls it.
 */
#ifndef BERNIE_PLAYER_RECOIL_H
#define BERNIE_PLAYER_RECOIL_H

#include "player/player.h"

void player_recoil_from_blow(Player *player);

#endif /* BERNIE_PLAYER_RECOIL_H */
