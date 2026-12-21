/*
 * game_walruses.[ch] - The Walrus Bruisers and the world (see game_walruses.h).
 */
#include "world/game_walruses.h"

#include <math.h>

#include "core/config.h"
#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_walruses(void *field, Rect box, int dir)
{
    return walruses_strike(field, box, dir);
}

/* The slam: every thin plate within reach of it, on the floor it stands on, gives way at once; and he is thrown back if he stands on that floor within reach. */
static void slam(Game *game, const Walrus *walrus)
{
    const Rect box = walrus_rect(walrus);
    const float middle = box.x + box.w / 2.0f;
    const int row = (int)floorf((box.y + box.h + 1.0f) / (float)TILE_SIZE);
    const int first = (int)floorf((middle - WALRUS_SLAM_REACH_PX) / (float)TILE_SIZE);
    const int last = (int)floorf((middle + WALRUS_SLAM_REACH_PX) / (float)TILE_SIZE);
    for (int col = first; col <= last; col++) {
        if (tilemap_get(&game->map, col, row) == TILE_THIN_ICE) {
            (void)thin_ice_shatter(&game->thin_ice, &game->map, col);
        }
    }
    const Body *body = &game->player.body;
    const float across = game_player_center_x(game) - middle;
    if (fabsf(across) <= WALRUS_SLAM_REACH_PX && game->player.on_ground && fabsf((body->pos.y + body->size.y) - (box.y + box.h)) < 4.0f) {
        (void)player_bump(&game->player, across < 0.0f ? -1 : 1);
    }
}

void game_update_walruses(Game *game)
{
    WalrusField *field = &game->falls.walruses;
    field->screen = game_fling_screen(game);
    walruses_update(field, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_walruses, field);
    for (int i = 0; i < MAX_WALRUSES; i++) {
        if (field->items[i].active && (field->items[i].events & WALRUS_EVENT_SLAM) != 0) {
            slam(game, &field->items[i]);
        }
    }
}

void game_shove_player_from_walruses(Game *game)
{
    const WalrusField *field = &game->falls.walruses;
    const int hit = walruses_touching(field, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Rect box = walrus_rect(&field->items[hit]);
    const float away = game_player_center_x(game) - (box.x + box.w / 2.0f);
    (void)player_bump(&game->player, away < 0.0f ? -1 : 1);
}
