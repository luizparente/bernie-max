/*
 * game_gargoyles.[ch] - See game_gargoyles.h.
 */
#include "world/game_gargoyles.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"
#include "world/game_watch.h"

static int strike_gargoyles(void *field, Rect box, int dir)
{
    return gargoyles_strike(field, box, dir);
}

void game_update_gargoyles(Game *game)
{
    GargoyleField *field = &game->clocktower.gargoyles;
    field->screen = game_fling_screen(game);
    field->stop_at = game->clocktower.pulse_at;
    field->stop_radius = game_watch_stop_radius(game);
    gargoyles_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_gargoyles, field);
}

void game_shove_player_from_gargoyles(Game *game)
{
    const GargoyleField *field = &game->clocktower.gargoyles;
    const Rect him = body_rect(&game->player.body);
    float from_x = 0.0f;
    const int hit = gargoyles_touching(field, him);
    if (hit >= 0) {
        const Rect box = gargoyle_rect(&field->items[hit]);
        from_x = box.x + box.w / 2.0f;
    } else if (!gargoyles_ring_hits(field, him, &from_x)) {
        return;
    }
    (void)player_bump(&game->player, game_player_center_x(game) < from_x ? -1 : 1);
}
