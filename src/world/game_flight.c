/*
 * game_flight.[ch] - The rule of a level in the sky (see game_flight.h).
 */
#include "world/game_flight.h"

#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "world/game_birds.h"
#include "world/game_stage_clear.h"
#include "world/game_witch.h"
#include "world/plane.h"

bool game_flying(const Game *game)
{
    return game != NULL && game->params.theme == LEVEL_THEME_SKY && !game->indoors;
}

void game_flight_seat_player(Game *game)
{
    const Vec2 neck = plane_neck(&game->plane);
    Player *player = &game->player;
    /* His head comes out at the neck: the standing sprite's head leans one pixel ahead of his body, 6 px in from its left edge. */
    player->body.pos = (Vec2){ neck.x - 1.0f - player->body.size.x / 2.0f, neck.y + 12.0f - player->body.size.y };
    player->body.vel = (Vec2){ 0.0f, 0.0f };
    player->facing = FACING_RIGHT;
    player->on_ground = true;
    player->snowless = true;
}

Input game_flight_finish_input(void)
{
    return (Input){ .held = BUTTON_RIGHT, .pressed = 0, .released = 0 };
}

void game_update_flight(Game *game, const Input *input)
{
    const bool cleared = game_stage_cleared(game);
    const Input finish = game_flight_finish_input();
    const float world_w = (float)(game->map.cols * TILE_SIZE);

    plane_update(&game->plane, cleared ? &finish : input, (float)game->view_w, world_w, cleared);
    game_flight_seat_player(game);
    game->camera.x = game->plane.scroll;                    /* the scene flows by at the plane's speed: it is not following the sprite */

    game_update_birds(game);
    game_update_witch(game);

    game->level_ticks++;
    if (cleared) {
        game->clear_ticks++;
    } else if (game->has_goal && game->plane.state == PLANE_FLYING && game->plane.pos.x >= game_goal_x(game)) {
        game_finish_stage(game);
    } else {
        (void)game_knock_plane_with_birds(game);
    }
}
