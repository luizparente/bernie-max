/*
 * game_bats.[ch] - The bats and the world.
 */
#include "world/game_bats.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

#include "world/game_claire.h"
#include "world/game_player.h"

void game_update_bats(Game *game, Vec2 middle, Vec2 size)
{
    const Rect box = { middle.x - size.x / 2.0f, middle.y - size.y / 2.0f, size.x, size.y };
    bats_update(&game->bats, middle, box, (float)game->view_w, game->camera.x,
                game->camera.x + (float)game->view_w);

    const int dir = (int)game->player.facing;
    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (bats_strike(&game->bats, fist, dir) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    int her_dir;
    if (game_claire_fist(game, &her_fist, &her_dir)) {                  /* his sister's fist, the same blow */
        (void)bats_strike(&game->bats, her_fist, her_dir);
    }
    /* A somersault in the air is a weapon: the spinning body, and the box under it while it falls, strike like a fist. */
    if (game->player.somersaulting) {
        const int toward = game->player.body.vel.x < 0.0f ? -1 : (game->player.body.vel.x > 0.0f ? 1 : dir);
        Rect stomp;
        (void)bats_strike(&game->bats, body_rect(&game->player.body), toward);
        if (player_stomp_rect(&game->player, &stomp)) {
            (void)bats_strike(&game->bats, stomp, toward);
        }
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)bats_strike(&game->bats, boomerang_rect(&game->player.boomerang), game->player.boomerang.dir);
    }
    if (fireball_flying(&game->fireball) &&
        bats_strike(&game->bats, fireball_rect(&game->fireball), game->fireball.dir) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }

    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && bats_strike(&game->bats, blow, blow_dir) > 0) {
        game_item_landed(game);
    }
}

void game_shove_player_from_bats(Game *game)
{
    const int hit = bats_touching(&game->bats, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const float away = game_player_center_x(game) - game->bats.items[hit].pos.x;
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -game->bats.items[hit].facing));
}
