/*
 * game_jumpers.[ch] - The Jack-in-the-Box Jumpers and the world (see game_jumpers.h).
 */
#include "world/game_jumpers.h"

#include <stddef.h>

#include "world/game_claire.h"
#include "world/game_fling.h"
#include "world/game_player.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

void game_update_jumpers(Game *game)
{
    JumperField *jumpers = &game->workshop.jumpers;
    jumpers->screen = game_fling_screen(game);
    jumpers_update(jumpers, game_player_center_x(game));

    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (jumpers_strike(jumpers, fist) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    if (game_claire_fist(game, &her_fist, NULL)) {                  /* his sister's fist, the same blow */
        (void)jumpers_strike(jumpers, her_fist);
    }
    if (game->player.somersaulting) {
        Rect stomp;
        if (player_stomp_rect(&game->player, &stomp) && jumpers_strike(jumpers, stomp) > 0) {
            game->player.body.vel.y = -JUMPER_STOMP_BOUNCE;
        }
        (void)jumpers_strike(jumpers, body_rect(&game->player.body));
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)jumpers_strike(jumpers, boomerang_rect(&game->player.boomerang));
    }
    if (fireball_flying(&game->fireball) && jumpers_strike(jumpers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir)) {
        if (jumpers_strike(jumpers, blow) > 0) {
            game_item_landed(game);
        }
    }
}

void game_shove_player_from_jumpers(Game *game)
{
    const JumperField *jumpers = &game->workshop.jumpers;
    const int hit = jumpers_touching(jumpers, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    (void)player_bump(&game->player, game_player_center_x(game) < jumpers->items[hit].feet.x ? -1 : 1);
}
