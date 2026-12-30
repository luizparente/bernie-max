/*
 * game_items.[ch] - The items he has found, in a game being played (see game_items.h).
 */
#include "world/game_items.h"

#include "player/player_hands.h"
#include "world/carry.h"
#include "world/game_fall.h"
#include "world/game_flight.h"
#include "world/game_player.h"
#include "world/game_slide.h"

void game_note_items(Game *game)
{
    game->items_found = carry_of(game).items.found;
}

bool game_take_in_hand(Game *game, StageItem item)
{
    const ItemBag bag = carry_of(game).items;
    if (!item_bag_has(&bag, item)) {
        return false;
    }
    game->items_found = bag.found;
    if (!game_flying(game) && !game_sliding(game)) {
        game_put_cane_back(game, game_player_center_x(game));
    }
    player_hold_item(&game->player, item);
    return true;
}
