/*
 * game_trundlers.[ch] - The Tin Soldier Trundlers and the world (see game_trundlers.h).
 */
#include "world/game_trundlers.h"

#include "world/game_claire.h"
#include "world/game_fling.h"
#include "world/game_player.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

void game_update_trundlers(Game *game)
{
    TrundlerField *trundlers = &game->workshop.trundlers;
    trundlers->screen = game_fling_screen(game);
    trundlers_update(trundlers, &game->map);

    const int dir = (int)game->player.facing;
    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (trundlers_strike(trundlers, fist, dir) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    int her_dir;
    if (game_claire_fist(game, &her_fist, &her_dir)) {                  /* his sister's fist, the same blow */
        (void)trundlers_strike(trundlers, her_fist, her_dir);
    }
    /* A somersault: the box under it as it falls tips a soldier over (and he bounces off it); the spinning body flings any other. */
    if (game->player.somersaulting) {
        const int toward = game->player.body.vel.x < 0.0f ? -1 : (game->player.body.vel.x > 0.0f ? 1 : dir);
        Rect stomp;
        if (player_stomp_rect(&game->player, &stomp) && trundlers_stomp(trundlers, stomp) > 0) {
            game->player.body.vel.y = -TRUNDLER_STOMP_BOUNCE;
        }
        (void)trundlers_strike(trundlers, body_rect(&game->player.body), toward);
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)trundlers_strike(trundlers, boomerang_rect(&game->player.boomerang), game->player.boomerang.dir);
    }
    if (fireball_flying(&game->fireball) && trundlers_strike(trundlers, fireball_rect(&game->fireball), game->fireball.dir) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir)) {
        if (trundlers_strike(trundlers, blow, blow_dir) > 0) {
            game_item_landed(game);
        }
    }
}

void game_shove_player_from_trundlers(Game *game)
{
    const TrundlerField *trundlers = &game->workshop.trundlers;
    const int hit = trundlers_touching(trundlers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Trundler *trundler = &trundlers->items[hit];
    const float away = game_player_center_x(game) - (trundler->body.pos.x + trundler->body.size.x / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -trundler->facing));
}
