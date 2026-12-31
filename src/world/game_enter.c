#include <math.h>
#include <stddef.h>

#include "core/camera.h"
#include "core/config.h"

#include "world/carry.h"
#include "world/game.h"
#include "world/game_barney.h"
#include "world/game_claire.h"
#include "world/game_player.h"

bool game_enter_room(Game *game, HouseRoom room, Vec2 feet, Facing facing)
{
    if (game == NULL) {
        return false;
    }
    const Carry carry = carry_of(game);
    const int entries = game->room_entries;
    Game next;
    if (!game_init_room(&next, game->view_w, room)) {
        return false;
    }
    game_free(game);
    *game = next;
    carry_apply(game, &carry);
    game->room_entries = entries + 1;
    game_place_player(game, feet, facing);
    return true;
}

bool game_enter_stage(Game *game, const struct Stage *stage, uint32_t seed)
{
    if (game == NULL || stage == NULL) {
        return false;
    }
    const Carry carry = carry_of(game);
    const int entries = game->room_entries;
    Game next;
    if (!game_init_stage(&next, game->view_w, stage, seed)) {
        return false;
    }
    game_free(game);
    *game = next;
    carry_apply(game, &carry);
    game->room_entries = entries + 1;
    return true;
}

void game_place_player(Game *game, Vec2 feet, Facing facing)
{
    if (game == NULL) {
        return;
    }
    Body *body = &game->player.body;
    body->pos = (Vec2){ feet.x - body->size.x / 2.0f, feet.y - body->size.y };
    body->vel = (Vec2){ 0.0f, 0.0f };
    game->player.facing = facing;
    game->spawn = feet;
    game->safe_feet = feet;
    game->safe_row = (int)floorf((feet.y + 0.5f) / (float)TILE_SIZE);
    camera_snap(&game->camera, game_player_center_x(game), game->view_w, game->map.cols * TILE_SIZE);
    if (game->claire.present) {
        game_bring_claire(game);                /* his sister comes through the door with him */
    }
    if (game->barney.present) {
        game_bring_barney(game);                /* ...and his dog */
    }
}
