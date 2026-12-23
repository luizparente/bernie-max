/*
 * player_glide.[ch] - The fan's glide (see player_glide.h).
 */
#include "player/player_glide.h"

#include "core/tuning.h"

void player_glide(Player *player, const Input *input)
{
    player->gliding = player->has_lantern && player->lantern_is_fan && !player->on_ground && !player->climbing && player->stagger_timer <= 0.0f &&
                      input_is_held(input, BUTTON_JUMP) && player->body.vel.y > 0.0f;
    if (player->gliding && player->body.vel.y > FAN_GLIDE_FALL_SPEED) {
        player->body.vel.y = FAN_GLIDE_FALL_SPEED;
        player->somersaulting = false;          /* the open fan stops the spin */
    }
}
