/*
 * game_gulls.[ch] - The seagulls and the world (see game_gulls.h).
 */
#include "world/game_gulls.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

#include "world/game_claire.h"
#include "world/game_player.h"

void game_update_gulls(Game *game, Vec2 middle)
{
    gulls_update(&game->gulls, middle, game->camera.x, game->camera.x + (float)game->view_w);

    const int dir = (int)game->player.facing;
    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (gulls_strike(&game->gulls, fist, dir) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    int her_dir;
    if (game_claire_fist(game, &her_fist, &her_dir)) {                  /* his sister's fist, the same blow */
        (void)gulls_strike(&game->gulls, her_fist, her_dir);
    }
    /* A somersault in the air is a weapon: the spinning body, and the box under it while it falls, strike like a fist. */
    if (game->player.somersaulting) {
        const int toward = game->player.body.vel.x < 0.0f ? -1 : (game->player.body.vel.x > 0.0f ? 1 : dir);
        Rect stomp;
        (void)gulls_strike(&game->gulls, body_rect(&game->player.body), toward);
        if (player_stomp_rect(&game->player, &stomp)) {
            (void)gulls_strike(&game->gulls, stomp, toward);
        }
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)gulls_strike(&game->gulls, boomerang_rect(&game->player.boomerang), game->player.boomerang.dir);
    }
    if (fireball_flying(&game->fireball) &&
        gulls_strike(&game->gulls, fireball_rect(&game->fireball), game->fireball.dir) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }

    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && gulls_strike(&game->gulls, blow, blow_dir) > 0) {
        game_item_landed(game);
    }
}

void game_shove_player_from_gulls(Game *game)
{
    const int hit = gulls_touching(&game->gulls, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const float away = game_player_center_x(game) - game->gulls.items[hit].pos.x;
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -game->gulls.items[hit].facing));
}
