/*
 * game_rollers.[ch] - The rolling toys and the world (see game_rollers.h).
 */
#include "world/game_rollers.h"

#include <stddef.h>

#include "world/game_claire.h"
#include "world/game_player.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

void game_update_rollers(Game *game)
{
    RollerField *rollers = &game->workshop.rollers;
    rollers_update(rollers, &game->map, game->camera.x, game->camera.x + (float)game->view_w, game->seed);

    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (rollers_strike(rollers, fist) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    if (game_claire_fist(game, &her_fist, NULL)) {                  /* his sister's fist, the same blow */
        (void)rollers_strike(rollers, her_fist);
    }
    if (game->player.somersaulting) {
        (void)rollers_strike(rollers, body_rect(&game->player.body));
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)rollers_strike(rollers, boomerang_rect(&game->player.boomerang));
    }
    if (fireball_flying(&game->fireball) && rollers_strike(rollers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir)) {
        if (rollers_strike(rollers, blow) > 0) {
            game_item_landed(game);
        }
    }
}

void game_shove_player_from_rollers(Game *game)
{
    const RollerField *rollers = &game->workshop.rollers;
    const int hit = rollers_touching(rollers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect toy = roller_rect(&rollers->items[hit]);
    (void)player_bump(&game->player, game_player_center_x(game) < toy.x + toy.w / 2.0f ? -1 : 1);
}
