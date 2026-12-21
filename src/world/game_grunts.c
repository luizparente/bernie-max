/*
 * game_grunts.[ch] - The Gumdrop Grunts and the world (see game_grunts.h).
 */
#include "world/game_grunts.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

#include "world/game_fling.h"
#include "world/game_claire.h"
#include "world/game_player.h"

void game_update_grunts(Game *game)
{
    game->grunts.screen = game_fling_screen(game);
    grunts_update(&game->grunts, &game->map);

    const int dir = (int)game->player.facing;
    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (grunts_strike(&game->grunts, fist, dir) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    int her_dir;
    if (game_claire_fist(game, &her_fist, &her_dir)) {                  /* his sister's fist, the same blow */
        (void)grunts_strike(&game->grunts, her_fist, her_dir);
    }
    /* A somersault: the box under it as it falls flattens a grunt (and he bounces off it); the spinning body flings any other. */
    if (game->player.somersaulting) {
        const int toward = game->player.body.vel.x < 0.0f ? -1 : (game->player.body.vel.x > 0.0f ? 1 : dir);
        Rect stomp;
        if (player_stomp_rect(&game->player, &stomp) && grunts_stomp(&game->grunts, stomp) > 0) {
            game->player.body.vel.y = -GRUNT_STOMP_BOUNCE;
        }
        (void)grunts_strike(&game->grunts, body_rect(&game->player.body), toward);
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)grunts_strike(&game->grunts, boomerang_rect(&game->player.boomerang), game->player.boomerang.dir);
    }
    if (fireball_flying(&game->fireball) &&
        grunts_strike(&game->grunts, fireball_rect(&game->fireball), game->fireball.dir) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }

    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && grunts_strike(&game->grunts, blow, blow_dir) > 0) {
        game_item_landed(game);
    }
}

void game_shove_player_from_grunts(Game *game)
{
    const int hit = grunts_touching(&game->grunts, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const float away = game_player_center_x(game) - (game->grunts.items[hit].body.pos.x + game->grunts.items[hit].body.size.x / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -game->grunts.items[hit].facing));
}
