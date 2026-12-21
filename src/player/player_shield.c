/*
 * player_shield.[ch] - The Holly Shield in his hand (see player_shield.h).
 */
#include "player/player_shield.h"

#include "core/config.h"
#include "player/player_body.h"

static bool shield_in_hand(const Player *player)
{
    return player->has_lantern && player->lantern_is_shield;
}

void player_shield_update(Player *player, const Input *input)
{
    player->shield_events = 0u;
    player->shield_glance = player->shield_glance > TICK_DT ? player->shield_glance - TICK_DT : 0.0f;
    player->shield_cooldown = player->shield_cooldown > TICK_DT ? player->shield_cooldown - TICK_DT : 0.0f;
    if (!shield_in_hand(player)) {
        player->shield_up = false;
        player->shield_dash = 0.0f;
        return;
    }
    const bool free = !player->climbing && !player_is_busy(player) && player->stagger_timer <= 0.0f;
    if (player->shield_dash > 0.0f) {
        if (!free) {
            player->shield_dash = 0.0f;                         /* knocked or grabbed: the dash is over */
            player->shield_cooldown = SHIELD_DASH_COOLDOWN;
            return;
        }
        player->shield_dash -= TICK_DT;
        player->body.vel.x = (float)player->facing * SHIELD_DASH_SPEED;
        if (player->shield_dash <= 0.0f) {
            player->shield_dash = 0.0f;
            player->shield_cooldown = SHIELD_DASH_COOLDOWN;     /* he recovers */
        }
        return;
    }
    const bool was_up = player->shield_up;
    /* Shift raises it (Shift is snow AND fire); Ctrl and Alt are fire and punch, so they punch (the user, 2026-12-20) */
    player->shield_up = free && !player->ducking && input_is_held(input, BUTTON_FIRE) && input_is_held(input, BUTTON_SNOW);
    if (player->shield_up && !was_up) {
        player->shield_events |= SHIELD_EVENT_RAISED;
    }
    const Button forward = player->facing == FACING_RIGHT ? BUTTON_RIGHT : BUTTON_LEFT;
    if (player->shield_up && player->on_ground && player->shield_cooldown <= 0.0f && input_was_pressed(input, forward)) {
        player->shield_dash = SHIELD_DASH_TIME;
        player->shield_events |= SHIELD_EVENT_DASH;
        player->body.vel.x = (float)player->facing * SHIELD_DASH_SPEED;
    }
}

bool player_shield_dashing(const Player *player)
{
    return shield_in_hand(player) && player->shield_dash > 0.0f;
}

bool player_shield_blocks(const Player *player, int push_dir)
{
    return shield_in_hand(player) && (player->shield_up || player->shield_dash > 0.0f) && (int)player->facing == -push_dir;
}

bool player_bump_projectile(Player *player, int push_dir)
{
    if (player_shield_blocks(player, push_dir)) {
        player->shield_events |= SHIELD_EVENT_GLANCE;
        player->shield_glance = SHIELD_GLANCE_TIME;
        return false;
    }
    return player_bump(player, push_dir);
}

Rect player_shield_bash_rect(const Player *player)
{
    const Body *body = &player->body;
    return (Rect){ player->facing == FACING_RIGHT ? body->pos.x + body->size.x : body->pos.x - SHIELD_DASH_REACH_PX, body->pos.y, SHIELD_DASH_REACH_PX, body->size.y };
}
