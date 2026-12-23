/*
 * carry.[ch] - What Bernie takes with him from one level to the next.
 */
#include "world/carry.h"

#include <string.h>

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
    carry.has_boomerang = player->has_boomerang;
    carry.has_lantern = player->has_lantern;
    carry.lantern_is_cannon = player->has_lantern && player->lantern_is_cannon;
    carry.lantern_is_yoyo = player->has_lantern && player->lantern_is_yoyo;
    carry.lantern_is_bell = player->has_lantern && player->lantern_is_bell;
    carry.lantern_is_bow = player->has_lantern && player->lantern_is_bow;
    carry.lantern_is_torch = player->has_lantern && player->lantern_is_torch;
    carry.lantern_is_harpoon = player->has_lantern && player->lantern_is_harpoon;
    carry.lantern_is_fan = player->has_lantern && player->lantern_is_fan;
    carry.lantern_is_shield = player->has_lantern && player->lantern_is_shield;
    carry.lantern_is_reins = player->has_lantern && player->lantern_is_reins;
    carry.lantern_is_watch = player->has_lantern && player->lantern_is_watch;
    carry.lantern_is_mirror = player->has_lantern && player->lantern_is_mirror;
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
    if (carry->claire) {
        game_bring_claire(game);
    } else if (game->claire.present && game->finale.kind == FINALE_NONE) {      /* (the ending: the two have long since met) */
        game->meeting = MEETING_PENDING;                /* he has not met her yet: they talk (game_meeting.h) */
    }
    if (carry->has_boomerang) {
        game->player.has_boomerang = true;
        memset(&game->player.boomerang, 0, sizeof game->player.boomerang);
        game->boomerang_item.active = false;        /* his one: its base stays, for a fall */
    } else if (carry->has_lantern) {
        game->player.has_lantern = true;
        game->player.lantern_is_cannon = carry->lantern_is_cannon;
        game->player.lantern_is_yoyo = carry->lantern_is_yoyo;
        game->player.lantern_is_bell = carry->lantern_is_bell;
        game->player.lantern_is_bow = carry->lantern_is_bow;
        game->player.lantern_is_torch = carry->lantern_is_torch;
        game->player.lantern_is_shield = carry->lantern_is_shield;
        game->player.lantern_is_reins = carry->lantern_is_reins;
        game->player.lantern_is_harpoon = carry->lantern_is_harpoon;
        game->player.lantern_is_watch = carry->lantern_is_watch;
        game->player.lantern_is_fan = carry->lantern_is_fan;
        game->player.lantern_is_mirror = carry->lantern_is_mirror;
        if (game->lantern_item.cannon == carry->lantern_is_cannon && game->lantern_item.yoyo == carry->lantern_is_yoyo && game->lantern_item.bell == carry->lantern_is_bell &&
            game->lantern_item.bow == carry->lantern_is_bow && game->lantern_item.torch == carry->lantern_is_torch && game->lantern_item.shield == carry->lantern_is_shield &&
            game->lantern_item.reins == carry->lantern_is_reins && game->lantern_item.harpoon == carry->lantern_is_harpoon &&
            game->lantern_item.watch == carry->lantern_is_watch && game->lantern_item.fan == carry->lantern_is_fan && game->lantern_item.mirror == carry->lantern_is_mirror) {
            game->lantern_item.active = false;         /* his one: its base stays, for a fall (the other kind lies on: he can swap) */
        }
    } else {
        game->player.sword_hits = carry->sword_hits;
    }
}
