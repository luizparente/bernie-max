/*
 * game_witch_fight.c - See game_witch_fight.h.
 */
#include "world/game_witch_fight.h"

#include "core/config.h"
#include "player/player_shield.h"
#include "world/game_blows.h"
#include "world/game_player.h"
#include "world/game_recoil.h"

#define BOSS_BOUNCE_SPEED 190.0f        /* off the top of her */

static int strike_witch(void *field, Rect box, int dir)
{
    (void)dir;
    return witch_boss_strike(field, box);
}

void game_update_witch_fight(Game *game)
{
    WitchBoss *witch = &game->finale.witch;
    if (!witch_boss_present(witch) || game_player_down(game)) {
        witch->events = 0;
        witch->clock += TICK_DT;            /* she waits, bobbing, for him to get up */
        return;
    }
    witch_boss_update(witch, body_rect(&game->player.body));
    game_apply_blows(game, strike_witch, witch);
    Rect stomp;
    if (player_stomp_rect(&game->player, &stomp) && witch_boss_strike(witch, stomp) > 0) {
        game->player.body.vel.y = -BOSS_BOUNCE_SPEED;
    }
}

void game_witch_catches_him(Game *game)
{
    Finale *f = &game->finale;
    if (f->phase != FIN_FIGHT || game->player.invulnerable_timer > 0.0f) {
        return;
    }
    float from_x = 0.0f;
    if (!witch_boss_catches(&f->witch, body_rect(&game->player.body), &from_x)) {
        return;
    }
    /* A shove, as from every creature, and no worse (the user, 2026-12-22); the Holly Shield takes even that. */
    if (player_bump_projectile(&game->player, game_player_center_x(game) < from_x ? -1 : 1)) {
        f->events |= FINEV_CAUGHT;
    }
}
