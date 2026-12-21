/*
 * game_recoil.[ch] - Bernie bounces when a blow of his lands (the user's class rule, 2026-12-20: "all enemies must make Bernie 'bounce' upon hitting them the first time. otherwise there's no feedback that damage
 * has been inflicted. this rule applies across the entire game, all enemies, present, past, and future"). His fist or sword (or the Icy Sword's blade) has struck a creature: he hops a little up and is nudged a
 * little back, as a Mario does off a stomped enemy, so every hit is felt even when the creature leaves the screen at once. Every rule that lets his melee strike a creature calls this when the strike landed
 * (game_blows.c does it for every creature that goes through game_apply_blows); a new creature's rule must too (stage-design "Standing class rules"). Claire's blows do not move him.
 */
#ifndef BERNIE_GAME_RECOIL_H
#define BERNIE_GAME_RECOIL_H

#include "world/game.h"

/* His blow landed this tick: the hop and the nudge back, unless he is climbing (a ladder holds him). */
void game_recoil_from_blow(Game *game);

#endif /* BERNIE_GAME_RECOIL_H */
