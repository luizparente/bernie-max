/*
 * player_duck.[ch] - Ducking: the crouch, its speed and standing up only when
 *   there is headroom.
 */
#include "player/player_duck.h"

#include "player/player_body.h"

void player_update_ducking(Player *player, const Input *input,
                           const TileMap *map)
{
    const bool wants_duck = player->on_ground &&
                            input_is_held(input, BUTTON_DOWN);

    if (wants_duck && !player->ducking) {
        player_set_height(player, player_duck_height(player));
        player->ducking = true;
    } else if (!wants_duck && player->ducking && player_has_headroom(player, map)) {
        player_set_height(player, player_stand_height(player));
        player->ducking = false;
    }
}
