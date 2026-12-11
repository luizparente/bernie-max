/*
 * player_jump.[ch] - Jumping: coyote time, the jump buffer, variable height
 *   and the somersault.
 */
#include "player/player_jump.h"

#include <math.h>

#include "core/tuning.h"
#include "player/player_body.h"

/*
 * True when he will touch down within the jump-buffer time. A press then is an
 * early press for the next jump (remembered, as always), not a somersault.
 */
static bool landing_imminent(const Player *player, const TileMap *map)
{
    const float vy = player->body.vel.y;
    if (vy <= 0.0f) {
        return false;
    }
    const float t = PLAYER_JUMP_BUFFER_TIME;
    const Rect below = { player->body.pos.x, player_feet_y(player),
                         player->body.size.x,
                         vy * t + 0.5f * GRAVITY * t * t };
    return tilemap_rect_has_support(map, below);
}

/* A second press in the air, once per jump, starts the somersault and throws him up again: the double jump. */
static bool try_somersault(Player *player, const Input *input,
                           const TileMap *map)
{
    if (!input_was_pressed(input, BUTTON_JUMP) || player->on_ground ||
        player->coyote_timer > 0.0f || player->somersault_used ||
        landing_imminent(player, map)) {
        return false;
    }
    player->somersaulting = true;
    player->somersault_used = true;
    player->body.vel.y = -sqrtf(2.0f * GRAVITY * PLAYER_DOUBLE_JUMP_HEIGHT);
    player->jumping = true;             /* rising on a jump again: letting go of the button cuts it short, as on the ground */
    player->jump_buffer_timer = 0.0f;   /* the press is spent: no jump on landing */
    player->punch_timer = 0.0f;
    return true;
}

void player_update_jump(Player *player, const Input *input, const TileMap *map)
{
    Vec2 *vel = &player->body.vel;

    /* Planted by Shift (on snow) he cannot jump (an early press is not remembered). */
    if (player_snow_key_down(player, input) || player_boom_planted(player)) {
        player->jump_buffer_timer = 0.0f;
    }

    if (player->jump_buffer_timer > 0.0f && player->coyote_timer > 0.0f) {
        vel->y = -PLAYER_JUMP_SPEED;
        player->jumping = true;
        player->on_ground = false;
        player->coyote_timer = 0.0f;
        player->jump_buffer_timer = 0.0f;
    } else if (try_somersault(player, input, map)) {
        return;
    } else if (player->jumping) {
        if (vel->y >= 0.0f) {
            player->jumping = false;
        } else if (!input_is_held(input, BUTTON_JUMP) &&
                   vel->y < -PLAYER_JUMP_CUT_SPEED) {
            vel->y = -PLAYER_JUMP_CUT_SPEED;
        }
    }
}
