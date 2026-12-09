/*
 * player_lantern.[ch] - The Fire Lantern in his hand: casting a fireball.
 */
#include "player/player_lantern.h"

#include <stddef.h>

#include "core/config.h"
#include "player/player_body.h"

Vec2 player_lantern_origin(const Player *player)
{
    const Body *body = &player->body;
    const float top = player->ducking ? PLAYER_FIST_TOP_DUCK : PLAYER_FIST_TOP_STAND;
    return (Vec2){
        /* Starts a pixel inside the fist so it leaves from it. */
        player->facing == FACING_RIGHT ? body->pos.x + body->size.x - 1.0f : body->pos.x - FIREBALL_SIZE + 1.0f,
        player_feet_y(player) - top + (PLAYER_FIST_HEIGHT - FIREBALL_SIZE) / 2.0f
    };
}

void player_lantern_try_cast(Player *player, const Input *input, const Fireball *fireball)
{
    if (!player->has_lantern || !input_was_pressed(input, BUTTON_FIRE) || player->climbing || player_is_busy(player) ||
        player->stagger_timer > 0.0f || (fireball != NULL && fireball_present(fireball))) {
        return;
    }
    player->punch_timer = PLAYER_PUNCH_DURATION;
    player->lantern_cast = true;
    player->lantern_released = false;
}

void player_lantern_advance(Player *player, Fireball *fireball)
{
    if (!player->lantern_cast) {
        return;
    }
    if (player->punch_timer <= 0.0f) {
        player->lantern_cast = false;      /* over, or cut short */
        return;
    }
    if (!player->lantern_released && PLAYER_PUNCH_DURATION - player->punch_timer >= PLAYER_LANTERN_RELEASE) {
        player->lantern_released = true;
        if (fireball != NULL) {
            (void)fireball_launch(fireball, player_lantern_origin(player), (int)player->facing);
        }
    }
}
