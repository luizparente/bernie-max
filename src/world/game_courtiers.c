/*
 * game_courtiers.[ch] - See game_courtiers.h.
 */
#include "world/game_courtiers.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike(void *field, Rect box, int dir)
{
    return courtiers_strike(field, box, dir);
}

void game_update_courtiers(Game *game)
{
    CourtierField *field = &game->halls.courtiers;
    field->screen = game_fling_screen(game);
    courtiers_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike, field);
}

void game_shove_player_from_courtiers(Game *game)
{
    const CourtierField *field = &game->halls.courtiers;
    const int hit = courtiers_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = courtier_rect(&field->items[hit]);
    (void)player_bump(&game->player, game_player_center_x(game) < box.x + box.w / 2.0f ? -1 : 1);
}
