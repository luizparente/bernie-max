/*
 * player_shield.[ch] - The Holly Shield in his hand (the Snow Fort's item, the user's brief of 2026-12-20): holding Shift (snow and fire together; or the pad's attack button) raises it in front of him (Ctrl and Alt are not the shield's keys: they still punch with it in hand, the user, 2026-12-20); a
 * projectile that comes at him from the front glances off it with a spark and does nothing (`player_bump_projectile`); holding it and pressing forward afresh is a short shield dash (SHIELD_DASH_TIME at
 * SHIELD_DASH_SPEED) that flings what it meets and smashes a cracked snow-brick wall (game_shield.h), and then he needs SHIELD_DASH_COOLDOWN to recover. It has no charges and no ammo. A raised shield
 * does not stop what touches him (a creature's body, spikes, a falling icicle): only the projectiles that fly at it. No SDL.
 */
#ifndef BERNIE_PLAYER_SHIELD_H
#define BERNIE_PLAYER_SHIELD_H

#include <stdbool.h>

#include "core/input.h"
#include "player/player.h"

/* What happened in the last tick (bits of Player.shield_events). */
enum {
    SHIELD_EVENT_RAISED = 1,    /* it has just come up */
    SHIELD_EVENT_DASH = 2,      /* a dash begins */
    SHIELD_EVENT_GLANCE = 4,    /* a projectile glanced off it */
    SHIELD_EVENT_SMASH = 8      /* the dash smashed a cracked wall */
};

/* One tick of it (after his run and jump have set his speed): raises or lowers it, starts a dash, and while one runs holds his speed at SHIELD_DASH_SPEED. Does nothing unless the shield is what he holds. */
void player_shield_update(Player *player, const Input *input);

/* Is a projectile that would push him toward `push_dir` (-1 or +1) stopped by the raised shield? True only for one that comes from the side he faces. */
bool player_shield_blocks(const Player *player, int push_dir);

/* A projectile hits him: the shield glances it off (true, with a spark event) or, with no shield up in front of it, it is `player_bump(push_dir)`. Returns whether he was hit. */
bool player_bump_projectile(Player *player, int push_dir);

/* Is he dashing with the shield now (the bash is a blow)? */
bool player_shield_dashing(const Player *player);

/* The box in front of him that a dash bashes with. */
Rect player_shield_bash_rect(const Player *player);

#endif /* BERNIE_PLAYER_SHIELD_H */
