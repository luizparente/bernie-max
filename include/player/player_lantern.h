/*
 * player_lantern.[ch] - The Fire Lantern in his hand: casting a fireball.
 */
#ifndef BERNIE_PLAYER_LANTERN_H
#define BERNIE_PLAYER_LANTERN_H

#include "player/player.h"

/*
 * Shift, a fresh press, with the lantern in his hand starts a cast: the punch's pose and timer (`punch_timer`, so on the
 * ground, ducked, walking or in the air he looks as he does punching) with `lantern_cast` set, so the fist strikes
 * nothing. Nothing starts while he is busy, reeling or on a ladder, or while a fireball exists (the one-at-a-time
 * rule: `fireball` may be NULL, for none).
 *
 * With the Peppermint Pop Cannon (`lantern_is_cannon`) the press only starts a charge (`cannon_charging`, `cannon_charge`); letting go casts: a disc, or
 * the swirl when fire was held CANNON_CHARGE_TIME. Being knocked, climbing or letting go of the cannon ends the charge without a shot.
 */
void player_lantern_try_cast(Player *player, const Input *input, const Fireball *fireball);

/*
 * Runs a cast: at PLAYER_LANTERN_RELEASE seconds in, the fireball leaves his fist (into `fireball`, which may be NULL).
 * A cast cut short (the punch timer cleared, as a somersault does) ends without a shot.
 */
void player_lantern_advance(Player *player, Fireball *fireball);

/* Where the fireball leaves from when he casts now: its top-left corner, level with his fist, at the end of his arm. */
Vec2 player_lantern_origin(const Player *player);

/* His fist's middle, where a tether is tied: the yo-yo's string. */
Vec2 player_lantern_hand(const Player *player);

#endif /* BERNIE_PLAYER_LANTERN_H */
