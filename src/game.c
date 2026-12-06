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

/* Penguins are thrown out of whatever the camera shows. */
static void show_screen_to_penguins(Game *game)
{
    enemies_set_screen(&game->enemies, game->camera.x,
                       game->camera.x + (float)game->view_w);
}

/* Puts Bernie back at the start of the current map with a clean slate. */
static void reset_run(Game *game)
{
    player_init(&game->player, game->spawn);
    projectile_pool_clear(&game->projectiles);
    projectile_pool_clear(&game->foe_balls);
    debris_pool_clear(&game->debris);
    game->level_ticks = 0;
    camera_snap(&game->camera, player_center_x(game), game->view_w,
                game->map.cols * TILE_SIZE);
    show_screen_to_penguins(game);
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
    game->boomerang_item = level.boomerang;
    game->enemies = level.enemies;
    game->trees = level.trees;
    game->snowmen = level.snowmen;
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
    enemies_clear(&game->enemies);          /* none: the room is for testing moves */
    canes_clear(&game->canes);
    /* The golden boomerang, a little further on, for trying out the throw. */
    boomerang_pickup_set(&game->boomerang_item,
                         (Vec2){ ((float)(pad + 9) + 0.5f) * (float)TILE_SIZE,
                                 (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                         false, 0.0f);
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

/* Snowballs and thrown canes that reach a penguin throw it out of the screen. */
static void strike_penguins_with_projectiles(Game *game)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &game->enemies.items[i];
        int dir;
        if (enemy_can_be_struck(enemy) &&
            projectile_strike(&game->projectiles, enemy_rect(enemy),
                              &game->debris, &dir)) {
            enemies_throw(&game->enemies, i, dir);
        }
    }
}

/* A snowman's ball the boomerang meets bursts on it. */
static void burst_snowballs_with_boomerang(Game *game)
{
    if (!game->player.boomerang.flying) {
        return;
    }
    int dir;
    while (projectile_strike(&game->foe_balls,
                             boomerang_rect(&game->player.boomerang),
                             &game->debris, &dir)) {
    }
}

/* A walking penguin that touches Bernie shoves him away from it. */
static void shove_player_from_penguins(Game *game)
{
    const int hit = enemies_touching(&game->enemies, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Enemy *enemy = &game->enemies.items[hit];
    const float away = player_center_x(game) -
                       (enemy->body.pos.x + enemy->body.size.x / 2.0f);
    (void)player_bump(&game->player,
                      away < 0.0f ? -1 : (away > 0.0f ? 1 : -(int)enemy->facing));
}

/* A snowman's ball that reaches Bernie bursts on him and knocks him back. */
static void hit_player_with_snowballs(Game *game)
{
    int dir;
    if (projectile_strike(&game->foe_balls, body_rect(&game->player.body),
                          &game->debris, &dir)) {
        (void)player_bump(&game->player, dir);
    }
}

void game_update(Game *game, const Input *input)
{
    show_screen_to_penguins(game);
    player_update(&game->player, input, &game->map, &game->canes,
                  &game->boomerang_item, &game->enemies, &game->projectiles,
                  &game->debris);
    player_update_boomerang(&game->player, &game->map, &game->enemies,
                            &game->debris);
    const Body *body = &game->player.body;
    enemies_update(&game->enemies, &game->map,
                   (Vec2){ player_center_x(game), body->pos.y + body->size.y });
    snowmen_update(&game->snowmen, &game->map, &game->foe_balls,
                   (Vec2){ player_center_x(game),
                           body->pos.y + body->size.y / 2.0f },
                   body->size, body->vel, (float)game->view_w);
    projectile_pool_update(&game->projectiles, &game->map, &game->debris);
    projectile_pool_update(&game->foe_balls, &game->map, &game->debris);
    (void)projectile_clash(&game->projectiles, &game->foe_balls, &game->debris);
    burst_snowballs_with_boomerang(game);
    hit_player_with_snowballs(game);
    strike_penguins_with_projectiles(game);
    shove_player_from_penguins(game);
    debris_pool_update(&game->debris);
    game->level_ticks++;

    camera_follow(&game->camera, player_center_x(game), game->view_w,
                  game->map.cols * TILE_SIZE);
    projectile_pool_cull(&game->projectiles,
                         game->camera.x - PROJECTILE_CULL_MARGIN_PX,
                         game->camera.x + (float)game->view_w +
                             PROJECTILE_CULL_MARGIN_PX);
    projectile_pool_cull(&game->foe_balls,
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
