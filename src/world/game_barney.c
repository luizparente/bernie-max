/*
 * game_barney.[ch] - Barney and the world (see game_barney.h).
 */
#include "world/game_barney.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "world/game_player.h"

#define SLEIGH_HEEL_PX  30.0f       /* while the sleigh comes down he keeps to this side of Bernie, out of its way... */
#define SLEIGH_EDGE_PX  20.0f       /* ...but on the screen */
#define SLEIGH_HOP_PX   26.0f

static BarneySenses senses_of_him(const Game *game)
{
    const Body *him = &game->player.body;
    return (BarneySenses){ .leader_feet = { game_player_center_x(game), him->pos.y + him->size.y }, .leader_facing = (int)game->player.facing,
                           .leader_grounded = game->player.on_ground, .leader_out = game_player_down(game),
                           .view = { game->camera.x, game->camera.x + (float)game->view_w }, .coins = &game->coins };
}

void game_hide_barney(Game *game)
{
    if (game->fort.present) {
        game->villagers.items[game->fort.barney_cell].barney = true;
    }
}

void game_bring_barney(Game *game)
{
    const BarneySenses senses = senses_of_him(game);
    barney_init(&game->barney, senses.leader_feet, game->player.facing, true);
    barney_place(&game->barney, &game->map, &senses);
}

void game_free_barney(Game *game)
{
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *captive = &game->villagers.items[i];
        if (captive->active && captive->barney && (captive->events & VILLAGER_EVENT_FREED) != 0) {
            barney_init(&game->barney, captive->feet, FACING_RIGHT, false);
        }
    }
}

void game_update_barney(Game *game)
{
    Barney *barney = &game->barney;
    if (!barney->present) {
        return;
    }
    if (!barney->met) {
        barney_wait(barney, game_player_center_x(game));
        return;
    }
    if (barney->motion == BARNEY_SEAT) {
        return;
    }
    BarneySenses senses = senses_of_him(game);
    if (game->finale.phase == FIN_SLEIGH_IN || game->finale.phase == FIN_PRAISE) {
        senses.leader_feet.x = maxf(senses.leader_feet.x - SLEIGH_HEEL_PX, game->camera.x + SLEIGH_EDGE_PX);
    }
    barney_update(barney, &game->map, &senses);
}

void game_barney_take_coins(Game *game)
{
    if (game->barney.present && game->barney.met) {
        game->money += COIN_VALUE * coins_collect(&game->coins, barney_reach(&game->barney));
    }
}

void game_barney_board(Game *game, float u)
{
    if (game->barney.present && u > 0.0f) {
        const Vec2 sleigh = game->finale.sleigh;
        barney_take_seat(&game->barney, (Vec2){ sleigh.x + SLEIGH_BARNEY_X, sleigh.y - SLEIGH_FLOOR_UP - SLEIGH_BARNEY_UP }, SLEIGH_HOP_PX, u);
    }
}
