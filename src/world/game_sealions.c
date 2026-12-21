/*
 * game_sealions.[ch] - The sealions and the world (see game_sealions.h).
 */
#include "world/game_sealions.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

#include <math.h>

#include "core/config.h"
#include "world/game_claire.h"
#include "world/game_player.h"

void game_update_sealions(Game *game)
{
    const Body *body = &game->player.body;
    const Vec2 feet = { game_player_center_x(game), body->pos.y + body->size.y };
    sealions_update(&game->sealions, &game->map, feet, body_rect(body), (float)game->view_w);

    for (int i = 0; i < MAX_SEALIONS; i++) {
        const Sealion *sealion = &game->sealions.items[i];
        if (sealion->active && (sealion->events & SEALION_EVENT_BURST) && sealion->home.x > 0.0f) {
            (void)thin_ice_shatter(&game->thin_ice, &game->map, (int)floorf(sealion->home.x / (float)TILE_SIZE));
        }
    }

    const int dir = (int)game->player.facing;
    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (sealions_strike(&game->sealions, fist, dir) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    int her_dir;
    if (game_claire_fist(game, &her_fist, &her_dir)) {                  /* his sister's fist, the same blow */
        (void)sealions_strike(&game->sealions, her_fist, her_dir);
    }
    if (game->player.somersaulting) {
        const int toward = game->player.body.vel.x < 0.0f ? -1 : (game->player.body.vel.x > 0.0f ? 1 : dir);
        Rect stomp;
        (void)sealions_strike(&game->sealions, body_rect(&game->player.body), toward);
        if (player_stomp_rect(&game->player, &stomp)) {
            (void)sealions_strike(&game->sealions, stomp, toward);
        }
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)sealions_strike(&game->sealions, boomerang_rect(&game->player.boomerang), game->player.boomerang.dir);
    }
    if (fireball_flying(&game->fireball) &&
        sealions_strike(&game->sealions, fireball_rect(&game->fireball), game->fireball.dir) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }

    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && sealions_strike(&game->sealions, blow, blow_dir) > 0) {
        game_item_landed(game);
    }
}

void game_shove_player_from_sealions(Game *game)
{
    const int hit = sealions_touching(&game->sealions, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Sealion *sealion = &game->sealions.items[hit];
    const float away = game_player_center_x(game) - (sealion->body.pos.x + sealion->body.size.x / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : (away > 0.0f ? 1 : -sealion->facing));
}
