/*
 * game_chuggers.[ch] - The Choo-Choo Chuggers and the world (see game_chuggers.h).
 */
#include "world/game_chuggers.h"

#include <stddef.h>

#include "world/game_claire.h"
#include "world/game_fling.h"
#include "world/game_player.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

void game_update_chuggers(Game *game)
{
    ChuggerField *chuggers = &game->workshop.chuggers;
    chuggers->screen = game_fling_screen(game);
    chuggers_update(chuggers);

    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (chuggers_strike(chuggers, fist) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    if (game_claire_fist(game, &her_fist, NULL)) {                  /* his sister's fist, the same blow */
        (void)chuggers_strike(chuggers, her_fist);
    }
    if (game->player.somersaulting) {
        Rect stomp;
        if (player_stomp_rect(&game->player, &stomp) && chuggers_strike(chuggers, stomp) > 0) {
            game->player.body.vel.y = -CHUGGER_BOUNCE;
        }
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)chuggers_strike(chuggers, boomerang_rect(&game->player.boomerang));
    }
    if (fireball_flying(&game->fireball) && chuggers_strike(chuggers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir)) {
        if (chuggers_strike(chuggers, blow) > 0) {
            game_item_landed(game);
        }
    }
}

void game_shove_player_from_chuggers(Game *game)
{
    const ChuggerField *chuggers = &game->workshop.chuggers;
    const int hit = chuggers_touching(chuggers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = chugger_rect(&chuggers->items[hit]);
    (void)player_bump(&game->player, game_player_center_x(game) < box.x + box.w / 2.0f ? -1 : 1);
}
