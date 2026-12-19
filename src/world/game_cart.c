/*
 * game_cart.[ch] - Abandoned Mine's Rail Run (see game_cart.h).
 */
#include "world/game_cart.h"

#include "core/config.h"
#include "world/game_player.h"

/* Is `x` on the stretch of track where the cart runs (and is the run still on: not won)? (The fields are read directly, so that the sound tool, which links only this file of the world, needs no more.) */
static bool on_the_run(const Game *game, float x)
{
    if (!game->mine.present || game->mine.layout.rail_first == 0 || game->clear_ticks > 0) {
        return false;
    }
    const MineLayout *lay = &game->mine.layout;
    return x >= (float)((lay->rail_first + MINE_RAIL_BOARD_COLS) * TILE_SIZE) && x < (float)(lay->bay_first * TILE_SIZE);
}

bool game_cart_riding(const Game *game)
{
    return game->respawn_ticks <= 0 && on_the_run(game, game_player_center_x(game));
}

bool game_cart_claire_riding(const Game *game)
{
    const Body *body = &game->claire.player.body;
    return game->claire.present && on_the_run(game, body->pos.x + body->size.x / 2.0f);
}

Input game_cart_input(const Input *input)
{
    Input forced = *input;
    forced.held = (forced.held | BUTTON_RIGHT) & ~(uint32_t)BUTTON_LEFT;
    forced.pressed &= ~(uint32_t)BUTTON_LEFT;
    return forced;
}

void game_cart_set_pace(Game *game)
{
    game->player.run_scale = game_cart_riding(game) ? MINE_CART_SPEED_SCALE : 0.0f;
}
