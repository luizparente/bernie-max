#include "game.h"

#include "levels.h"

/* How far below the map Bernie may fall before he is put back at the start. */
#define RESPAWN_MARGIN_PX 64.0f

bool game_init(Game *game, int cols)
{
    if (!levels_load_test_room(&game->map, &game->spawn, cols)) {
        return false;
    }
    player_init(&game->player, game->spawn);
    projectile_pool_clear(&game->projectiles);
    debris_pool_clear(&game->debris);
    return true;
}

void game_free(Game *game)
{
    tilemap_free(&game->map);
}

void game_update(Game *game, const Input *input)
{
    player_update(&game->player, input, &game->map, &game->projectiles,
                  &game->debris);
    projectile_pool_update(&game->projectiles, &game->map);
    debris_pool_update(&game->debris);

    if (game->player.body.pos.y >
        tilemap_pixel_height(&game->map) + RESPAWN_MARGIN_PX) {
        player_init(&game->player, game->spawn);
    }
}
