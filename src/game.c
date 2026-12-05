#include "game.h"

#include <string.h>

#include "config.h"
#include "levels.h"

/* How far below the map Bernie may fall before it counts as a death. */
#define DEATH_MARGIN_PX 64.0f

/* Snowballs this far beyond the view are still kept; further out they go. */
#define PROJECTILE_CULL_MARGIN_PX 64.0f

static float player_center_x(const Game *game)
{
    return game->player.body.pos.x + game->player.body.size.x / 2.0f;
}

/* Puts Bernie back at the start of the current map with a clean slate. */
static void reset_run(Game *game)
{
    player_init(&game->player, game->spawn);
    projectile_pool_clear(&game->projectiles);
    debris_pool_clear(&game->debris);
    game->level_ticks = 0;
    camera_snap(&game->camera, player_center_x(game), game->view_w,
                game->map.cols * TILE_SIZE);
}

/*
 * Builds the level for game->seed and swaps it in, so a failed attempt leaves
 * the map being played untouched.
 */
static bool load_generated_level(Game *game)
{
    Level level;
    if (!level_generate(&level, &game->params, game->seed)) {
        return false;
    }
    tilemap_free(&game->map);
    game->map = level.map;
    game->canes = level.canes;
    game->spawn = level.spawn;
    game->goal_col = level.goal_col;
    game->goal_row = level.goal_row;
    game->has_goal = true;
    return true;
}

bool game_init(Game *game, int view_w, uint32_t seed, const LevelParams *params)
{
    memset(game, 0, sizeof *game);
    game->view_w = view_w;
    game->generated = true;
    game->params = *params;
    level_params_sanitize(&game->params);
    game->seed = seed;

    if (!load_generated_level(game)) {
        return false;
    }
    reset_run(game);
    return true;
}

bool game_init_test_room(Game *game, int view_w)
{
    memset(game, 0, sizeof *game);
    game->view_w = view_w;

    if (!levels_load_test_room(&game->map, &game->spawn, view_w / TILE_SIZE)) {
        return false;
    }
    /* One cane between the spawn and the low bar, for Bernie to walk behind. */
    const int pad = (game->map.cols - TEST_ROOM_COLS) / 2;
    canes_clear(&game->canes);
    (void)canes_add(&game->canes,
                    (Vec2){ ((float)(pad + 3) + 0.5f) * (float)TILE_SIZE,
                            (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                    false);
    reset_run(game);
    return true;
}

void game_free(Game *game)
{
    tilemap_free(&game->map);
}

float game_goal_x(const Game *game)
{
    return ((float)game->goal_col + 0.5f) * (float)TILE_SIZE;
}

/* A death restarts the same level, rebuilt so broken presents come back. */
static void handle_death(Game *game)
{
    game->deaths++;
    if (game->generated) {
        (void)load_generated_level(game);   /* on failure keep the old map */
    }
    reset_run(game);
}

static void handle_goal(Game *game)
{
    const uint32_t current = game->seed;

    game->levels_completed++;
    game->seed = level_next_seed(current);
    if (!load_generated_level(game)) {
        game->seed = current;               /* replay this level instead */
        (void)load_generated_level(game);
    }
    reset_run(game);
}

void game_update(Game *game, const Input *input)
{
    player_update(&game->player, input, &game->map, &game->canes,
                  &game->projectiles, &game->debris);
    projectile_pool_update(&game->projectiles, &game->map, &game->debris);
    debris_pool_update(&game->debris);
    game->level_ticks++;

    camera_follow(&game->camera, player_center_x(game), game->view_w,
                  game->map.cols * TILE_SIZE);
    projectile_pool_cull(&game->projectiles,
                         game->camera.x - PROJECTILE_CULL_MARGIN_PX,
                         game->camera.x + (float)game->view_w +
                             PROJECTILE_CULL_MARGIN_PX);

    if (game->player.body.pos.y >
        tilemap_pixel_height(&game->map) + DEATH_MARGIN_PX) {
        handle_death(game);
    } else if (game->has_goal && player_center_x(game) >= game_goal_x(game)) {
        handle_goal(game);
    }
}
