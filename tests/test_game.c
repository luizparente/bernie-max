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

/* Row of the first solid tile going down column `col`. */
static int ground_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row)) {
            return row;
        }
    }
    return -1;
}

/* Stands him on the ground just before the first pit, a moment, so that the
 * game knows where he last stood. Returns the pit's column. */
static int stand_before_the_pit(Game *game)
{
    const int pit = first_pit_col(&game->map);
    CHECK(pit > 2);
    const int row = ground_row(&game->map, pit - 2);
    game->player.body.pos = (Vec2){ (float)((pit - 2) * TILE_SIZE) + 2.0f,
                                    (float)(row * TILE_SIZE) -
                                    game->player.body.size.y };
    tick(game, 0, 6);
    CHECK(game->player.on_ground);
    return pit;
}

static void fall_into_the_pit(Game *game, int pit)
{
    game->player.body.pos = (Vec2){ (float)(pit * TILE_SIZE) + 2.0f,
                                    10.0f * (float)TILE_SIZE };
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    game->player.on_ground = false;
    CHECK(tick_until_up(game, 0, &game->deaths, 4 * TICKS_PER_SECOND));
}

static void test_falling_in_a_pit_does_not_restart_the_level(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));

    const int pit = stand_before_the_pit(&game);
    tilemap_set(&game.map, 3, 12, TILE_EMPTY);          /* something already broken */
    const int enemies = enemies_count(&game.enemies);
    const int ticks = game.level_ticks;
    const float camera = game.camera.x;
    fall_into_the_pit(&game, pit);

    /* The level goes on as it was: nothing rebuilt, the clock still running. */
    CHECK(game.deaths == 1);
    CHECK(game.levels_completed == 0);
    CHECK(game.seed == 21);
    CHECK(tilemap_get(&game.map, 3, 12) == TILE_EMPTY);
    CHECK(enemies_count(&game.enemies) == enemies);
    CHECK(game.level_ticks > ticks);
    CHECK(game.camera.x >= camera - 0.001f);

    /* He is out of the game and the countdown starts at five. */
    CHECK(game_player_down(&game));
    CHECK(game_respawn_seconds(&game) == 5);
    game_free(&game);
}

static void test_the_countdown_runs_five_seconds_while_the_world_goes_on(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    fall_into_the_pit(&game, stand_before_the_pit(&game));
    CHECK(game_respawn_seconds(&game) == 5);

    /* 5, 4, 3, 2, 1: a second each (this tick was the first of the five). */
    int shown[6] = { 0 };
    int total = 0;
    while (game_player_down(&game) && total < 10 * TICKS_PER_SECOND) {
        shown[game_respawn_seconds(&game)]++;
        tick(&game, BUTTON_RIGHT | BUTTON_JUMP | BUTTON_SNOW, 1);     /* ignored */
        total++;
    }
    CHECK(total == 5 * TICKS_PER_SECOND);
    for (int n = 1; n <= 5; n++) {
        CHECK(shown[n] == TICKS_PER_SECOND);
    }
    CHECK(shown[0] == 0);
    CHECK(game_respawn_seconds(&game) == 0);
    CHECK(!game_player_down(&game));

    /* The world moved on meanwhile: the clock ran, a second fall costs again. */
    CHECK(game.level_ticks > 5 * TICKS_PER_SECOND);
    CHECK(game.deaths == 1);
    game_free(&game);
}

static void test_bernie_waits_out_of_sight_and_ignores_the_input(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    fall_into_the_pit(&game, stand_before_the_pit(&game));

    const Vec2 parked = game.player.body.pos;
    CHECK(parked.y + game.player.body.size.y <= 0.0f);   /* above the screen */
    tick(&game, BUTTON_RIGHT | BUTTON_JUMP, 120);
    CHECK_NEAR(game.player.body.pos.x, parked.x, 0.001f);
    CHECK_NEAR(game.player.body.pos.y, parked.y, 0.001f);
    CHECK(game.deaths == 1);                            /* not a second fall */
    game_free(&game);
}

static void test_bernie_drops_in_from_the_top_flashing_on_solid_ground(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    const int pit = stand_before_the_pit(&game);
    const Vec2 stood = game.safe_feet;
    fall_into_the_pit(&game, pit);
    while (game_player_down(&game)) {
        tick(&game, 0, 1);
    }

    /* He is let go above the screen, and flashes as after a shove. */
    CHECK(!game_player_down(&game));
    CHECK(game.player.body.pos.y + game.player.body.size.y <= 0.0f);
    CHECK(game.player.invulnerable_timer > 1.5f);
    bool fell_in = false;
    for (int i = 0; i < 5 * TICKS_PER_SECOND && !game.player.on_ground; i++) {
        tick(&game, 0, 1);
        fell_in = fell_in || game.player.body.vel.y > 100.0f;
    }
    CHECK(fell_in);
    CHECK(game.player.on_ground);
    CHECK(game.deaths == 1);

    /* He landed on ground, away from any edge, near where he last stood. */
    const Body *body = &game.player.body;
    const float feet = body->pos.y + body->size.y;
    const int row = (int)floorf((feet + 0.5f) / (float)TILE_SIZE);
    for (float dx = -16.0f; dx <= 16.0f; dx += 4.0f) {
        CHECK(tilemap_is_solid(&game.map,
                               (int)floorf((body->pos.x + 6.0f + dx) / (float)TILE_SIZE),
                               row));
    }
    CHECK(fabsf(body->pos.x + 6.0f - stood.x) <= RESPAWN_SEARCH_PX);
    CHECK(fabsf(body->pos.x + 6.0f - stood.x) <= 80.0f);    /* a pit is not far */
    CHECK(body->pos.x + 6.0f < (float)(pit * TILE_SIZE) + 4.0f ||
          body->pos.x + 6.0f > (float)((pit + 1) * TILE_SIZE));  /* not in it */

    /* The flashing lasts a while longer, and then he is as any other time. */
    CHECK(game.player.invulnerable_timer > 0.0f);
    tick(&game, 0, 3 * TICKS_PER_SECOND);
    CHECK(game.player.invulnerable_timer == 0.0f);
    game_free(&game);
}

static void test_a_penguin_cannot_shove_him_while_he_flashes(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    fall_into_the_pit(&game, stand_before_the_pit(&game));
    while (game_player_down(&game)) {
        tick(&game, 0, 1);
    }
    CHECK(!player_bump(&game.player, 1));
    game_free(&game);
}

static void test_he_comes_back_empty_handed(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    const int pit = stand_before_the_pit(&game);
    const int canes = canes_count(&game.canes);
    game.player.sword_hits = 3;                         /* a worn cane in hand */
    fall_into_the_pit(&game, pit);
    CHECK(!player_has_sword(&game.player));             /* lost, for good... */
    tick(&game, 0, 8 * TICKS_PER_SECOND);
    CHECK(!player_has_sword(&game.player));
    CHECK(game.player.on_ground);
    CHECK(canes_count(&game.canes) == canes);           /* ...and not put back anywhere */

    /* A cane he was in the middle of grabbing for a throw goes too. */
    const int again = stand_before_the_pit(&game);
    game.player.snow_active = true;
    game.player.cane_throw = true;
    game.player.cane_grabbed = true;
    game.player.grabbed_hits = 4;
    fall_into_the_pit(&game, again);
    CHECK(!player_has_sword(&game.player));
    CHECK(!game.player.snow_active && !game.player.cane_grabbed);
    CHECK(canes_count(&game.canes) == canes);
    game_free(&game);
}

static void test_the_boomerang_reappears_where_it_was_collected(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    CHECK(game.boomerang_item.active);
    const BoomerangPickup home = game.boomerang_item;

    /* He took it (and it is out in the air as he falls). */
    game.boomerang_item.active = false;
    game.player.has_boomerang = true;
    game.player.boomerang.flying = true;
    game.player.boomerang.pos = (Vec2){ 10.0f, 10.0f };
    const int pit = stand_before_the_pit(&game);
    fall_into_the_pit(&game, pit);
    CHECK(!game.player.has_boomerang);                  /* he has lost it... */
    CHECK(!game.player.boomerang.flying);
    CHECK(game.boomerang_item.active);                  /* ...it stands again */
    CHECK_NEAR(game.boomerang_item.base.x, home.base.x, 0.001f);
    CHECK_NEAR(game.boomerang_item.base.y, home.base.y, 0.001f);
    CHECK(game.boomerang_item.flipped == home.flipped);
    tick(&game, 0, 8 * TICKS_PER_SECOND);
    CHECK(!game.player.has_boomerang && game.boomerang_item.active);   /* still there */

    /* A fall without it changes nothing about it. */
    const BoomerangPickup standing = game.boomerang_item;
    fall_into_the_pit(&game, stand_before_the_pit(&game));
    CHECK(game.boomerang_item.active);
    CHECK_NEAR(game.boomerang_item.base.x, standing.base.x, 0.001f);
    game_free(&game);
}

static void test_he_comes_down_where_the_air_is_open(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    const int pit = stand_before_the_pit(&game);
    /* A roof over the ground he stood on, wide enough to be in the way. */
    const int col = (int)floorf(game.safe_feet.x / (float)TILE_SIZE);
    for (int c = col - 3; c <= col + 3; c++) {
        tilemap_set(&game.map, c, 1, TILE_BRICK);
    }
    fall_into_the_pit(&game, pit);
    while (game_player_down(&game)) {
        tick(&game, 0, 1);
    }
    const float x = game.player.body.pos.x + 6.0f;
    CHECK(x < (float)((col - 3) * TILE_SIZE) - 8.0f ||
          x > (float)((col + 4) * TILE_SIZE) + 8.0f);   /* not under the roof */
    for (int i = 0; i < 5 * TICKS_PER_SECOND && !game.player.on_ground; i++) {
        tick(&game, 0, 1);
    }
    CHECK(game.player.on_ground);
    CHECK(game.player.body.pos.y + game.player.body.size.y >=
          (float)(2 * TILE_SIZE));                      /* it did not land on the roof */
    game_free(&game);
}

static void test_he_can_fall_again_and_again(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    for (int round = 1; round <= 3; round++) {
        const int pit = stand_before_the_pit(&game);
        fall_into_the_pit(&game, pit);
        CHECK(game.deaths == round);
        CHECK(game_player_down(&game));
        tick(&game, 0, 5 * TICKS_PER_SECOND + 3 * TICKS_PER_SECOND);
        CHECK(!game_player_down(&game) && game.player.on_ground);
    }
    game_free(&game);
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

static void test_the_test_room_has_no_goal_and_brings_him_back(void)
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
    tick(&game, 0, 8 * TICKS_PER_SECOND);               /* the wait, and the drop */
    CHECK(!game_player_down(&game) && game.player.on_ground);
    CHECK(fabsf(game.player.body.pos.x + game.player.body.size.x / 2.0f -
                game.spawn.x) < 24.0f);
    game_free(&game);
}

static void test_distant_snowballs_are_removed(void)
{
    const LevelParams params = level_params_for_difficulty(0.0f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 5, &params));

    /* Throw along the flat run-in; the ball leaves the view and is culled. */
    tick(&game, BUTTON_SNOW, 60);
    CHECK(projectile_pool_flying_count(&game.projectiles) == 1);
    tick(&game, 0, 5 * TICKS_PER_SECOND);
    CHECK(projectile_pool_flying_count(&game.projectiles) == 0);
    game_free(&game);
}

void test_game(void)
{
    test_a_new_game_starts_at_the_beginning();
    test_the_camera_follows_bernie_through_the_level();
    test_falling_in_a_pit_does_not_restart_the_level();
    test_the_countdown_runs_five_seconds_while_the_world_goes_on();
    test_bernie_waits_out_of_sight_and_ignores_the_input();
    test_bernie_drops_in_from_the_top_flashing_on_solid_ground();
    test_a_penguin_cannot_shove_him_while_he_flashes();
    test_he_comes_back_empty_handed();
    test_the_boomerang_reappears_where_it_was_collected();
    test_he_comes_down_where_the_air_is_open();
    test_he_can_fall_again_and_again();
    test_reaching_the_goal_starts_a_different_level();
    test_the_test_room_has_no_goal_and_brings_him_back();
    test_distant_snowballs_are_removed();
}
