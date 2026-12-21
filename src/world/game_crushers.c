/*
 * game_crushers.[ch] - The Candy Cane Crushers and the world (see game_crushers.h).
 */
#include "world/game_crushers.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

#include "world/game_fling.h"
#include "world/game_claire.h"
#include "world/game_player.h"

void game_update_crushers(Game *game)
{
    game->crushers.screen = game_fling_screen(game);
    crushers_update(&game->crushers, &game->map, game_player_center_x(game));

    const int dir = (int)game->player.facing;
    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (crushers_hit(&game->crushers, fist, dir) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    int her_dir;
    if (game_claire_fist(game, &her_fist, &her_dir)) {                  /* his sister's fist, the same blow */
        (void)crushers_hit(&game->crushers, her_fist, her_dir);
    }
    if (game->player.somersaulting) {
        const int toward = game->player.body.vel.x < 0.0f ? -1 : (game->player.body.vel.x > 0.0f ? 1 : dir);
        Rect stomp;
        (void)crushers_hit(&game->crushers, body_rect(&game->player.body), toward);
        if (player_stomp_rect(&game->player, &stomp)) {
            (void)crushers_hit(&game->crushers, stomp, toward);
        }
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)crushers_hit(&game->crushers, boomerang_rect(&game->player.boomerang), game->player.boomerang.dir);
    }
    if (fireball_flying(&game->fireball) && crushers_hit(&game->crushers, fireball_rect(&game->fireball), game->fireball.dir) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }

    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && crushers_hit(&game->crushers, blow, blow_dir) > 0) {
        game_item_landed(game);
    }
}

void game_shove_player_from_crushers(Game *game)
{
    const Rect body = body_rect(&game->player.body);
    const int hit = crushers_touching(&game->crushers, body);
    if (hit >= 0) {
        const Body *crusher = &game->crushers.items[hit].body;
        const float away = game_player_center_x(game) - (crusher->pos.x + crusher->size.x / 2.0f);
        (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -game->crushers.items[hit].facing));
        return;
    }
    const int shock = crushers_shock_touching(&game->crushers, body);
    if (shock >= 0) {
        (void)player_bump(&game->player, game->crushers.shocks[shock].dir);            /* the ripple carries him the way it runs */
    }
}
