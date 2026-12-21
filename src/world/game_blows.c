/*
 * game_blows.[ch] - Every blow Bernie (and Claire) can strike with (see game_blows.h).
 */
#include "world/game_blows.h"

#include "world/game_claire.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

void game_apply_blows(Game *game, BlowStrike strike, void *field)
{
    const int dir = (int)game->player.facing;
    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (strike(field, fist, dir) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    Rect her_fist;
    int her_dir;
    if (game_claire_fist(game, &her_fist, &her_dir)) {                  /* his sister's fist, the same blow */
        (void)strike(field, her_fist, her_dir);
    }
    if (game->player.somersaulting) {                                   /* the spinning body flings what it meets */
        const int toward = game->player.body.vel.x < 0.0f ? -1 : (game->player.body.vel.x > 0.0f ? 1 : dir);
        (void)strike(field, body_rect(&game->player.body), toward);
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)strike(field, boomerang_rect(&game->player.boomerang), game->player.boomerang.dir);
    }
    if (fireball_flying(&game->fireball) && strike(field, fireball_rect(&game->fireball), game->fireball.dir) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && strike(field, blow, blow_dir) > 0) {
        game_item_landed(game);
    }
}
