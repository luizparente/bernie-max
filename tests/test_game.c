#include <math.h>

#include "config.h"
#include "game.h"
#include "input.h"
#include "levelgen.h"
#include "test.h"

#define VIEW_W 480
#define BOTTOM_ROW (SCREEN_H / TILE_SIZE - 1)

static void tick(Game *game, uint32_t buttons, int count)
{
    static Input input;
    for (int i = 0; i < count; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

/* Ticks until `*counter` goes up (a death, a finished level); true if it did. */
static bool tick_until_up(Game *game, uint32_t buttons, const int *counter,
                          int limit)
{
    const int before = *counter;
    for (int i = 0; i < limit && *counter == before; i++) {
        tick(game, buttons, 1);
    }
    return *counter != before;
}

/* First column where the floor is missing. */
static int first_pit_col(const TileMap *map)
{
    for (int col = 0; col < map->cols; col++) {
        if (tilemap_get(map, col, BOTTOM_ROW) == TILE_EMPTY) {
            return col;
        }
    }
    return -1;
}

static bool maps_equal(const TileMap *a, const TileMap *b)
{
    if (a->cols != b->cols || a->rows != b->rows) {
        return false;
    }
    for (int row = 0; row < a->rows; row++) {
        for (int col = 0; col < a->cols; col++) {
            if (tilemap_get(a, col, row) != tilemap_get(b, col, row)) {
                return false;
            }
        }
    }
    return true;
}

static void test_a_new_game_starts_at_the_beginning(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 77, &params));

    CHECK(game.generated && game.has_goal);
    CHECK(game.map.cols == LEVEL_LENGTH_COLS);
    CHECK(game.seed == 77);
    CHECK(game.deaths == 0 && game.levels_completed == 0);
    CHECK_NEAR(game.camera.x, 0.0f, 0.001f);
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f,
               game.spawn.x, 0.01f);
    game_free(&game);
}

static void test_the_camera_follows_bernie_through_the_level(void)
{
    LevelParams params = level_params_for_difficulty(0.0f);
    params.pit_weight = params.step_weight = 0;     /* nothing in the way */
    params.block_weight = params.bar_weight = 0;
    Game game;
    CHECK(game_init(&game, VIEW_W, 5, &params));

    /* Walk along: the camera scrolls once he passes 45% of the screen. */
    tick(&game, BUTTON_RIGHT, 150);
    const float center = game.player.body.pos.x + game.player.body.size.x / 2.0f;
    CHECK(center > 216.0f);
    CHECK(game.camera.x > 0.0f);
    CHECK_NEAR(center - game.camera.x, 216.0f, 0.5f);
    game_free(&game);
}

static void test_falling_in_a_pit_restarts_the_same_level(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    Game fresh;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    CHECK(game_init(&fresh, VIEW_W, 21, &params));

    /* Break something first, to see that the restart brings it back. */
    const int pit = first_pit_col(&game.map);
    CHECK(pit > 0);
    tilemap_set(&game.map, 3, 12, TILE_EMPTY);
    game.player.body.pos = (Vec2){ (float)(pit * TILE_SIZE) + 2.0f,
                                   10.0f * (float)TILE_SIZE };
    CHECK(tick_until_up(&game, 0, &game.deaths, 4 * TICKS_PER_SECOND));

    CHECK(game.deaths == 1);
    CHECK(game.levels_completed == 0);
    CHECK(game.seed == 21);
    CHECK(maps_equal(&game.map, &fresh.map));       /* rebuilt, same level */
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f,
               game.spawn.x, 0.01f);
    CHECK_NEAR(game.camera.x, 0.0f, 0.001f);
    CHECK(game.level_ticks == 0);                   /* the clock restarted */

    game_free(&game);
    game_free(&fresh);
}

static void test_reaching_the_goal_starts_a_different_level(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    Game first;
    CHECK(game_init(&first, VIEW_W, 21, &params));

    /* Stand just before the pole, on the ground, and step into it. */
    const float goal = game_goal_x(&game);
    game.player.body.pos = (Vec2){ goal - 12.0f,
                                   (float)(game.goal_row * TILE_SIZE) -
                                   game.player.body.size.y };
    CHECK(tick_until_up(&game, BUTTON_RIGHT, &game.levels_completed, 30));

    CHECK(game.levels_completed == 1);
    CHECK(game.deaths == 0);
    CHECK(game.seed == level_next_seed(21));
    CHECK(!maps_equal(&game.map, &first.map));
    CHECK(game.map.cols == LEVEL_LENGTH_COLS);
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f,
               game.spawn.x, 0.01f);

    game_free(&game);
    game_free(&first);
}

static void test_the_test_room_has_no_goal_and_respawns(void)
{
    Game game;
    CHECK(game_init_test_room(&game, VIEW_W));
    CHECK(!game.generated && !game.has_goal);
    CHECK(game.map.cols == VIEW_W / TILE_SIZE);

    /* The room is narrower than the view, so it stays centred. */
    tick(&game, BUTTON_RIGHT, 60);
    CHECK_NEAR(game.camera.x, (float)(-((VIEW_W - game.map.cols * TILE_SIZE) / 2)),
               0.001f);

    game.player.body.pos.y = tilemap_pixel_height(&game.map) + 200.0f;
    CHECK(tick_until_up(&game, 0, &game.deaths, 2));
    CHECK(game.deaths == 1);
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f,
               game.spawn.x, 0.01f);
    game_free(&game);
}

static void test_distant_snowballs_are_removed(void)
{
    const LevelParams params = level_params_for_difficulty(0.0f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 5, &params));

    /* Throw along the flat run-in; the ball leaves the view and is culled,
     * freeing the throw. */
    tick(&game, BUTTON_THROW, 1);
    CHECK(projectile_pool_flying_count(&game.projectiles) == 1);
    tick(&game, 0, 5 * TICKS_PER_SECOND);
    CHECK(projectile_pool_flying_count(&game.projectiles) == 0);
    game_free(&game);
}

void test_game(void)
{
    test_a_new_game_starts_at_the_beginning();
    test_the_camera_follows_bernie_through_the_level();
    test_falling_in_a_pit_restarts_the_same_level();
    test_reaching_the_goal_starts_a_different_level();
    test_the_test_room_has_no_goal_and_respawns();
    test_distant_snowballs_are_removed();
}
