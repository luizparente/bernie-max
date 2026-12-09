/*
 * carry.[ch] - What Bernie takes with him from one level to the next.
 */
#include "world/carry.h"

#include <string.h>

Carry carry_of(const Game *game)
{
    Carry carry = { 0, 0, false, false };
    if (game == NULL) {
        return carry;
    }
    const Player *player = &game->player;
    carry.money = game->money;
    carry.has_boomerang = player->has_boomerang;
    carry.has_lantern = player->has_lantern;
    if (player_has_sword(player)) {
        carry.sword_hits = player->sword_hits;
    } else if (player->snow_active && player->cane_throw && player->cane_grabbed &&
               !player->snow_thrown) {
        carry.sword_hits = player->grabbed_hits;    /* taken from the ground, not yet thrown */
    }
    return carry;
}

void carry_apply(Game *game, const Carry *carry)
{
    if (game == NULL || carry == NULL) {
        return;
    }
    game->money = carry->money;
    if (carry->has_boomerang) {
        game->player.has_boomerang = true;
        memset(&game->player.boomerang, 0, sizeof game->player.boomerang);
        game->boomerang_item.active = false;        /* his one: its base stays, for a fall */
    } else if (carry->has_lantern) {
        game->player.has_lantern = true;
        game->lantern_item.active = false;             /* his one: its base stays, for a fall */
    } else {
        game->player.sword_hits = carry->sword_hits;
    }
}
