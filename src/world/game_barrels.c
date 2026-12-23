/*
 * game_barrels.[ch] - The rolling cargo and the world (see game_barrels.h).
 */
#include "world/game_barrels.h"

#include "world/game_thing_blows.h"
#include "world/game_player.h"

static int smash_barrels(void *field, Rect box, int dir)
{
    (void)dir;
    return barrels_strike(field, box);
}

void game_update_barrels(Game *game)
{
    BarrelField *field = &game->wreck.barrels;
    const float left = game->camera.x;
    barrels_update(field, &game->map, left, left + (float)game->view_w, game_player_center_x(game));
    game_strike_machines(game, smash_barrels, field);
}

void game_shove_player_from_barrels(Game *game)
{
    const BarrelField *field = &game->wreck.barrels;
    const int hit = barrels_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const float going = field->items[hit].body.vel.x;
    const float away = game_player_center_x(game) - (field->items[hit].body.pos.x + field->items[hit].body.size.x / 2.0f);
    (void)player_bump(&game->player, going < 0.0f ? -1 : (going > 0.0f ? 1 : (away < 0.0f ? -1 : 1)));
}
