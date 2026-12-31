/*
 * carry.[ch] - What Bernie takes with him from one level to the next.
 */
#include "world/carry.h"

#include <stddef.h>

#include "items/icy_sword.h"
#include "player/player_hands.h"
#include "world/game_barney.h"
#include "world/game_claire.h"

Carry carry_of(const Game *game)
{
    Carry carry = { 0 };
    if (game == NULL) {
        return carry;
    }
    const Player *player = &game->player;
    carry.money = game->money;
    carry.claire = game->claire.present && game->meeting == MEETING_NONE;        /* (a meeting cut short is not a meeting) */
    carry.barney = game->barney.present && game->barney.met;
    carry.items = (ItemBag){ .found = game->items_found, .held = player_item(player) };
    item_bag_add(&carry.items, carry.items.held);
    carry.sword_hits = carry.items.held == STAGE_ITEM_NONE ? player_cane_hits(player) : 0;
    return carry;
}

/* The level's own `item` is the one he comes in with: it is not lying there too. */
static void take_away(Game *game, StageItem item)
{
    if (item == STAGE_ITEM_BOOMERANG) {
        game->boomerang_item.active = false;
    } else if (item == STAGE_ITEM_ICY_SWORD) {
        for (int i = 0; i < MAX_CANES; i++) {
            if (cane_is_icy(&game->canes.items[i])) {
                canes_take(&game->canes, i);
            }
        }
    } else if (item == player_item_lying(&game->lantern_item)) {
        game->lantern_item.active = false;
    }
}

void carry_apply(Game *game, const Carry *carry)
{
    if (game == NULL || carry == NULL) {
        return;
    }
    game->money = carry->money;
    if (carry->claire) {
        game_bring_claire(game);
    } else if (game->claire.present && game->finale.kind == FINALE_NONE) {      /* (the ending: the two have long since met) */
        game->meeting = MEETING_PENDING;                /* he has not met her yet: they talk (game_meeting.h) */
    }
    if (carry->barney) {
        game_bring_barney(game);
    } else {
        game_hide_barney(game);                         /* he has yet to find him: in the Snow Fort, one of the cells is his */
    }
    game->items_found = carry->items.found;
    player_hold_item(&game->player, carry->items.held);
    if (carry->items.held == STAGE_ITEM_NONE) {
        game->player.sword_hits = carry->sword_hits;
    }
    take_away(game, carry->items.held);
}
