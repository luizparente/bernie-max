/*
 * player_attack.h - One attack button for a controller that has only one.
 *
 * The keyboard has a key for each attack: X punches, Shift throws snow (and uses
 * whatever he holds: the boomerang, the lantern, the cannon, the yo-yo). A USB
 * controller has a single attack button, A (BUTTON_ATTACK, core/padmap.h), so it
 * picks the attack, in this order:
 *
 *   1. an item in his hand: the boomerang (not while it is away), the Fire Lantern,
 *      the Pop Cannon or the Yo-Yo press Shift's buttons (snow + fire, as Shift does);
 *      a cane or the Icy Sword in his hand is swung, which is a punch (Shift would
 *      throw the cane away)
 *   2. snow: he stands on a surface with snow to scoop (`on_snow`): a snowball
 *   3. otherwise: a punch
 *
 * The choice is made when A goes down and kept until it is let go, so that holding
 * A scoops and throws snowballs on and on, the cannon charges for as long as A
 * is held, and walking onto snow or picking something up mid-hold changes nothing
 * until the next press. This runs between the platform layer and input_update(),
 * so the game itself never sees BUTTON_ATTACK.
 */
#ifndef BERNIE_PLAYER_ATTACK_H
#define BERNIE_PLAYER_ATTACK_H

#include <stdint.h>

#include "player/player.h"

typedef struct AttackPad {
    uint32_t mode;      /* the Buttons that the A being held stands for (0 when it is up) */
    int down;           /* A was down at the last call */
} AttackPad;

/*
 * Replaces BUTTON_ATTACK in `held` with the buttons for the attack `player` can do now
 * (kept while it stays down). With no player (a menu, the map, the pause menu) A is a
 * punch, which is what chooses there.
 */
uint32_t attack_resolve(AttackPad *pad, const Player *player, uint32_t held);

#endif /* BERNIE_PLAYER_ATTACK_H */
