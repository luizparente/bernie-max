/*
 * game_snipers.[ch] - The Icing Snipers and the world (see game_snipers.h).
 */
#include "world/game_snipers.h"

#include <stddef.h>
#include "world/game_fling.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

#include "world/game_claire.h"
#include "world/game_player.h"

void game_update_snipers(Game *game)
{
    const Body *body = &game->player.body;
    const Vec2 feet = { game_player_center_x(game), body->pos.y + body->size.y };
    const Rect box = body_rect(body);
    game->snipers.screen = game_fling_screen(game);
    if (snipers_update(&game->snipers, &game->map, feet, box) > 0 || snipers_patch_touching(&game->snipers, box)) {
        game->player.sticky_timer = STICKY_SECONDS;
    }

    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (snipers_strike(&game->snipers, fist) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    if (game_claire_fist(game, &her_fist, NULL)) {                  /* his sister's fist, the same blow */
        (void)snipers_strike(&game->snipers, her_fist);
    }
    if (game->player.somersaulting) {
        Rect stomp;
        (void)snipers_strike(&game->snipers, box);
        if (player_stomp_rect(&game->player, &stomp)) {
            (void)snipers_strike(&game->snipers, stomp);
        }
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)snipers_strike(&game->snipers, boomerang_rect(&game->player.boomerang));
    }
    if (fireball_flying(&game->fireball) && snipers_strike(&game->snipers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }

    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && snipers_strike(&game->snipers, blow) > 0) {
        game_item_landed(game);
    }
}

void game_shove_player_from_snipers(Game *game)
{
    const int hit = snipers_touching(&game->snipers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const float away = game_player_center_x(game) - game->snipers.items[hit].feet.x;
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -game->snipers.items[hit].facing));
}
