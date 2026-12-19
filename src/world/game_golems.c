/*
 * game_golems.[ch] - The Stone Golems and the world (see game_golems.h).
 */
#include "world/game_golems.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_golems(void *field, Rect box, int dir)
{
    return golems_strike(field, box, dir);
}

void game_update_golems(Game *game)
{
    GolemField *field = &game->mine.golems;
    field->screen = game_fling_screen(game);
    golems_update(field, &game->map);
    game_apply_blows(game, strike_golems, field);
}

void game_shove_player_from_golems(Game *game)
{
    int hit = golems_touching(&game->mine.golems, body_rect(&game->player.body));
    if (hit < 0 && game->player.on_ground) {
        hit = golems_shocking(&game->mine.golems, body_rect(&game->player.body));        /* the slam's wave runs along the floor: he must be off it */
    }
    if (hit < 0) {
        return;
    }
    const Rect box = golem_rect(&game->mine.golems.items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
