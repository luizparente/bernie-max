/*
 * game_tank.[ch] - The Cannon Tank and the world (see game_tank.h).
 */
#include "world/game_tank.h"
#include "world/game_item_blow.h"
#include "world/game_recoil.h"

#include <math.h>

#include "core/config.h"
#include "world/game_player.h"
#include "world/level_builder.h"

static bool in_arena(const Game *game)
{
    return game_player_center_x(game) >= (float)((game->village.arena_first + TANK_WAKE_COLS_IN) * TILE_SIZE);
}

/* The door: a wall of iron that grows out of the ground on the arena's second column, row by row, behind him (there is no cut to another scene: the street goes on to the boss). */
static int door_col(const Game *game)
{
    return game->village.arena_first + 1;
}

static void grow_door(Game *game)
{
    game->arena_door_events = 0;
    if (!game->arena_locked || game->arena_door_rows >= TANK_ARENA_DOOR_ROWS) {
        return;
    }
    const int row = BASE_SURFACE_ROW - 1 - game->arena_door_rows;
    const Rect tile = { (float)(door_col(game) * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };
    if (rect_overlaps(tile, body_rect(&game->player.body))) {
        return;                                                  /* he has come back into its column: it waits until he is out */
    }
    game->arena_door_timer += TICK_DT;
    if (game->arena_door_timer < TANK_DOOR_ROW_TIME) {
        return;
    }
    game->arena_door_timer = 0.0f;
    tilemap_set(&game->map, door_col(game), row, TILE_ROCK);
    game->arena_door_events |= ARENA_DOOR_EVENT_ROSE;
    game->arena_door_events |= game->arena_door_rows == 0 ? ARENA_DOOR_EVENT_BEGIN : 0u;
    game->arena_door_rows++;
    game->arena_door_events |= game->arena_door_rows == TANK_ARENA_DOOR_ROWS ? ARENA_DOOR_EVENT_SHUT : 0u;
}

Vec2 game_arena_door_dust_at(const Game *game)
{
    return (Vec2){ ((float)door_col(game) + 0.5f) * (float)TILE_SIZE, (float)((BASE_SURFACE_ROW - game->arena_door_rows) * TILE_SIZE) };
}

static int strike_with(Game *game, Rect area)
{
    return tank_strike(&game->tank, area);
}

void game_update_tank(Game *game)
{
    Tank *tank = &game->tank;
    if (!tank->present) {
        return;
    }
    if (!game->arena_locked && in_arena(game)) {
        game->arena_locked = true;
        game->arena_camera_floor = game->camera.x;              /* the camera is where it was: it never jumps, it only stops going back */
        tank_wake(tank);
    }
    grow_door(game);
    tank_update(tank, &game->map, game_player_center_x(game));

    Rect fist;
    if (player_fist_rect(&game->player, &fist) && !player_sword_is_icy(&game->player)) {
        if (strike_with(game, fist) > 0) {
            game_recoil_from_blow(game);                                /* he bounces: every hit is felt */
        }
    }
    if (game->player.somersaulting) {
        Rect stomp;
        int result = strike_with(game, body_rect(&game->player.body));
        if (player_stomp_rect(&game->player, &stomp)) {
            const int onto = strike_with(game, stomp);
            result = onto > result ? onto : result;
        }
        if (result > 0 && game->player.body.vel.y > 0.0f) {
            game->player.body.vel.y = -TANK_BOUNCE_SPEED;       /* he bounces off it, hurt or not */
        }
    }
    if (game->player.has_boomerang && game->player.boomerang.flying) {
        (void)strike_with(game, boomerang_rect(&game->player.boomerang));
    }
    if (fireball_flying(&game->fireball) && strike_with(game, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }

    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir) && strike_with(game, blow) > 0) {
        game_item_landed(game);
    }
}

void game_shove_player_from_tank(Game *game)
{
    const Tank *tank = &game->tank;
    const Rect body = body_rect(&game->player.body);
    const bool over_it = body.y + body.h <= tank->pos.y + TANK_HEIGHT * 0.5f && game->player.body.vel.y < 0.0f;     /* rising off it after a stomp, or leaping over */
    if (tank_shell_touching(tank, body)) {
        (void)player_bump(&game->player, game_player_center_x(game) < tank->pos.x + TANK_WIDTH / 2.0f ? -1 : 1);
    } else if (tank_touching(tank, body) && !over_it) {
        (void)player_bump(&game->player, game_player_center_x(game) < tank->pos.x + TANK_WIDTH / 2.0f ? -1 : 1);
    }
}

void game_hold_arena_camera(Game *game)
{
    if (!game->arena_locked) {
        return;
    }
    /* No cut to another scene (the user, 2026-12-11: the boss is in the same scene he came through): the camera keeps following him, and what it may not
     * show of the street behind him slides to the arena's start at a walking pace, so the arena comes into frame as a scroll, never a jump. */
    const float left = (float)(game->village.arena_first * TILE_SIZE);
    game->arena_camera_floor = fminf(left, game->arena_camera_floor + ARENA_CAMERA_GLIDE_SPEED * TICK_DT);
    if (game->camera.x < game->arena_camera_floor) {
        game->camera.x = game->arena_camera_floor;
    }
}

bool game_tank_defeated(const Game *game)
{
    return game->tank.present && tank_defeated(&game->tank);
}
