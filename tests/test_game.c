#include <math.h>
#include <stdlib.h>

#include "world/game_fall.h"
#include "world/game_stage_clear.h"
#include "world/stage.h"
#include "core/tuning.h"
#include <string.h>
#include "core/config.h"
#include "world/game.h"
#include "world/game_lava.h"
#include "world/debris.h"
#include "core/input.h"
#include "world/levelgen.h"
#include "world/levels.h"
#include "alloc_fault.h"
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

/* Puts a coin lying at `centre`, old enough to be taken. */
static void lay_coin(Game *game, Vec2 centre)
{
    for (int i = 0; i < MAX_COINS; i++) {
        if (!game->coins.items[i].active) {
            game->coins.items[i] = (Coin){ 0 };
            Coin *coin = &game->coins.items[i];
            coin->active = true;
            coin->resting = true;
            coin->age = 1.0f;
            coin->spin_dir = 1.0f;
            coin->body.size = (Vec2){ COIN_SIZE, COIN_SIZE };
            coin->body.pos = (Vec2){ centre.x - COIN_SIZE / 2.0f,
                                     centre.y - COIN_SIZE / 2.0f };
            return;
        }
    }
}

/* A pool state whose next present gives exactly `wanted` coins. */
static void next_present_gives(Game *game, int wanted)
{
    for (uint32_t seed = 1; seed < 5000; seed++) {
        CoinPool probe = game->coins;
        probe.rng.state = seed * 2654435761u + 12345u;
        CoinPool trial = probe;
        if (coins_burst(&trial, (Vec2){ 0.0f, 0.0f }) == wanted) {
            game->coins.rng.state = probe.rng.state;
            return;
        }
    }
    CHECK(false);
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
    const int penguins = penguins_count(&game.penguins);
    const int ticks = game.level_ticks;
    const float camera = game.camera.x;
    fall_into_the_pit(&game, pit);

    /* The level goes on as it was: nothing rebuilt, the clock still running. */
    CHECK(game.deaths == 1);
    CHECK(game.levels_completed == 0);
    CHECK(game.seed == 21);
    CHECK(tilemap_get(&game.map, 3, 12) == TILE_EMPTY);
    CHECK(penguins_count(&game.penguins) == penguins);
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

/* The cane he held (worn, or the Icy Sword) is put back on the nearest floor to where he fell, with the wear it had. */
static const Cane *planted_with(const Game *game, int hits)
{
    for (int i = 0; i < MAX_CANES; i++) {
        if (game->canes.items[i].active && game->canes.items[i].hits_left == hits) {
            return &game->canes.items[i];
        }
    }
    return NULL;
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
    CHECK(!player_has_sword(&game.player));             /* lost from his hand... */
    tick(&game, 0, 8 * TICKS_PER_SECOND);
    CHECK(!player_has_sword(&game.player));
    CHECK(game.player.on_ground);
    CHECK(canes_count(&game.canes) == canes + 1);       /* ...and stands again (2026-12-10, every item), beside the pit, with its wear */
    const Cane *back = planted_with(&game, 3);
    CHECK(back != NULL && abs((int)(back->base.x / (float)TILE_SIZE) - pit) <= 3);
    CHECK(tilemap_is_solid(&game.map, (int)(back->base.x / (float)TILE_SIZE), (int)(back->base.y / (float)TILE_SIZE)));

    /* A cane he was in the middle of grabbing for a throw goes too. */
    const int again = stand_before_the_pit(&game);
    game.player.snow_active = true;
    game.player.cane_throw = true;
    game.player.cane_grabbed = true;
    game.player.grabbed_hits = 4;
    (void)again;
    game_begin_fall(&game);                             /* at once: a few ticks on, the throw would be under way, and he would not hold it */
    CHECK(!player_has_sword(&game.player));
    CHECK(!game.player.snow_active && !game.player.cane_grabbed);
    CHECK(canes_count(&game.canes) == canes + 2 && planted_with(&game, 4) != NULL);   /* it too goes back, as worn as it was */
    game_free(&game);
}

static void test_the_boomerang_reappears_on_the_ground_nearest_the_pit_he_fell_in(void)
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
    CHECK(game.boomerang_item.active);                  /* ...it stands again, not where it first appeared but beside the pit */
    CHECK(fabsf(game.boomerang_item.base.x - home.base.x) > 4.0f * (float)TILE_SIZE);
    const int bank = (int)(game.boomerang_item.base.x / (float)TILE_SIZE);
    CHECK(abs(bank - pit) <= 3);
    CHECK(!lava_in_column(&game.map, bank));            /* on firm ground, never over the pit */
    CHECK(tilemap_is_solid(&game.map, bank, (int)(game.boomerang_item.base.y / (float)TILE_SIZE)));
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

static void test_a_broken_present_throws_out_coins(void)
{
    Game game;
    CHECK(game_init_test_room(&game, VIEW_W));
    const int pad = (game.map.cols - TEST_ROOM_COLS) / 2;
    const int col = pad + 12;
    CHECK(tilemap_get(&game.map, col, 11) == TILE_PRESENT);
    next_present_gives(&game, 5);
    game.canes.items[0].active = false;
    game.player.body.pos.x = (float)(col * TILE_SIZE) - 15.0f;
    tick(&game, 0, 8);
    CHECK(coins_pool_active_count(&game.coins) == 0);

    tick(&game, BUTTON_PUNCH, 12);
    CHECK(tilemap_get(&game.map, col, 11) == TILE_EMPTY);       /* it broke... */
    CHECK(coins_pool_active_count(&game.coins) + game.money / COIN_VALUE == 5);
    /* ...and the coins came out of it, not out of nowhere. */
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &game.coins.items[i];
        if (coin->active) {
            CHECK(fabsf(coin->body.pos.x - (float)(col * TILE_SIZE)) < 200.0f);
        }
    }
    game_free(&game);

    /* A present can give none. */
    CHECK(game_init_test_room(&game, VIEW_W));
    for (uint32_t seed = 1; seed < 999; seed++) {
        game.coins.rng.state = seed * 2654435761u + 5u;
        CoinPool trial = game.coins;
        if (coins_burst(&trial, (Vec2){ 0.0f, 0.0f }) == 0) {
            break;
        }
    }
    game.debris.present_count = 0;
    (void)debris_burst_tile(&game.debris, col, 11, TILE_PRESENT);
    tick(&game, 0, 1);
    CHECK(coins_pool_active_count(&game.coins) == 0);
    game_free(&game);
}

static void test_walking_past_a_coin_takes_it_and_adds_to_the_money(void)
{
    Game game;
    CHECK(game_init_test_room(&game, VIEW_W));
    game.canes.items[0].active = false;
    const float feet = game.player.body.pos.y + game.player.body.size.y;
    lay_coin(&game, (Vec2){ game.player.body.pos.x + 70.0f, feet - COIN_SIZE / 2.0f });
    lay_coin(&game, (Vec2){ game.player.body.pos.x + 110.0f, feet - COIN_SIZE / 2.0f });
    tick(&game, 0, 5);
    CHECK(game.money == 0 && coins_pool_active_count(&game.coins) == 2);

    tick(&game, BUTTON_RIGHT | BUTTON_DOWN, 240);       /* duck-walk under the bar */
    CHECK(game.money == 2 * COIN_VALUE);
    CHECK(coins_pool_active_count(&game.coins) == 0);   /* both gone */
    game_free(&game);
}

static void test_a_coin_that_is_high_above_him_stays_where_it_is(void)
{
    Game game;
    CHECK(game_init_test_room(&game, VIEW_W));
    game.canes.items[0].active = false;
    lay_coin(&game, (Vec2){ game.player.body.pos.x + 20.0f, 40.0f });
    tick(&game, BUTTON_RIGHT, 20);
    CHECK(game.money == 0);
    game_free(&game);
}

static void test_money_and_coins_go_on_through_a_fall_and_money_through_a_level(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    game.money = 7;
    const int pit = stand_before_the_pit(&game);
    lay_coin(&game, (Vec2){ 30.0f * (float)TILE_SIZE, 100.0f });
    fall_into_the_pit(&game, pit);
    CHECK(game.money == 7);                             /* nothing is lost in a hole */
    CHECK(coins_pool_active_count(&game.coins) == 1);   /* nor does the level restart */
    tick(&game, 0, 8 * TICKS_PER_SECOND);
    CHECK(game.money == 7);

    /* A new level starts with no coins about but keeps what he has. */
    const float goal = game_goal_x(&game);
    game.player.body.pos = (Vec2){ goal - 12.0f,
                                   (float)(game.goal_row * TILE_SIZE) -
                                   game.player.body.size.y };
    CHECK(tick_until_up(&game, BUTTON_RIGHT, &game.levels_completed, 30));
    CHECK(game.money == 7);
    CHECK(coins_pool_active_count(&game.coins) == 0);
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


/* ---- A single stage (chosen from the map) ------------------------------------------------ */

static void stand_before_the_pole(Game *game)
{
    game->player.body.pos = (Vec2){ game_goal_x(game) - 12.0f,
                                    (float)(game->goal_row * TILE_SIZE) -
                                    game->player.body.size.y };
}

static void test_what_he_carries_goes_with_him_to_the_next_level(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    game.money = 9;
    game.player.sword_hits = 3;                         /* a worn cane in hand */
    game.boomerang_item.active = true;
    stand_before_the_pole(&game);
    CHECK(tick_until_up(&game, BUTTON_RIGHT, &game.levels_completed, 30));
    CHECK(game.money == 9);
    CHECK(game.player.sword_hits == 3);                 /* still wielding it, as worn as it was */
    CHECK(game.boomerang_item.active);                  /* the new level's own boomerang stands */

    /* The golden boomerang, thrown and still in the air, comes back to his hand. */
    game.boomerang_item.active = false;
    game.player.sword_hits = 0;
    game.player.has_boomerang = true;
    game.player.boomerang.flying = true;
    game.player.boomerang.pos = (Vec2){ 50.0f, 50.0f };
    game.player.boom_active = true;
    stand_before_the_pole(&game);
    CHECK(tick_until_up(&game, BUTTON_RIGHT, &game.levels_completed, 30));
    CHECK(game.levels_completed == 2);
    CHECK(player_boomerang_in_hand(&game.player));
    CHECK(!game.boomerang_item.active);                 /* it is his: the level's own is not a second one */
    CHECK(!game.player.boom_active);
    game_free(&game);
}

static void test_a_stage_is_one_level_of_its_kind_and_does_not_start_another(void)
{
    const StageList list = stage_list();
    const Stage *stage = stage_at(&list, 0);
    Game game;
    Game same;
    CHECK(stage != NULL);
    CHECK(game_init_stage(&game, VIEW_W, stage, 1u));
    CHECK(game_init_stage(&same, VIEW_W, stage, 1u));
    CHECK(game.single_stage && game.clear_ticks == 0);
    CHECK(game.seed == 1u);
    CHECK(maps_equal(&game.map, &same.map));                 /* the same seed is the same level... */

    Game other;
    CHECK(game_init_stage(&other, VIEW_W, stage, 2u));
    CHECK(other.seed == 2u && !maps_equal(&game.map, &other.map));   /* ...a new seed is a new one */
    game_free(&other);

    Game plain;
    const LevelParams params = stage_params(stage);
    CHECK(game_init(&plain, VIEW_W, 1u, &params));
    CHECK(!plain.single_stage);

    stand_before_the_pole(&game);
    CHECK(tick_until_up(&game, BUTTON_RIGHT, &game.clear_ticks, 30));
    CHECK(game_stage_cleared(&game) && game.clear_ticks == 1);
    CHECK(game.levels_completed == 0 && game.seed == 1u);   /* no next level */
    CHECK(maps_equal(&game.map, &same.map));
    game_free(&game);
    game_free(&same);
    game_free(&plain);
}

static void test_a_won_stage_takes_the_hands_off_the_controls_and_hops_for_joy(void)
{
    const StageList list = stage_list();
    const Stage *stage = stage_at(&list, 0);
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, stage, 1u));
    stand_before_the_pole(&game);
    CHECK(tick_until_up(&game, BUTTON_RIGHT, &game.clear_ticks, 30));

    /* He is let go of the keys: holding Right takes him nowhere. */
    Input input = { 0, 0, 0 };
    float x = game.player.body.pos.x;
    int hops = 0;
    bool was_airborne = false;
    while (!game_stage_over(&game) && game.clear_ticks < 600) {
        const Input hands = game_clear_input(&game);
        CHECK((hands.held & ~(uint32_t)BUTTON_JUMP) == 0u);  /* only ever the jump button */
        input_update(&input, BUTTON_RIGHT | BUTTON_PUNCH);   /* the real keys are ignored */
        game_update(&game, &input);
        const bool airborne = !game.player.on_ground;
        hops += airborne && !was_airborne ? 1 : 0;
        was_airborne = airborne;
        CHECK(fabsf(game.player.body.pos.x - x) < 2.0f);
        x = game.player.body.pos.x;
    }
    CHECK(hops >= 2);
    CHECK(game_stage_over(&game));
    CHECK_NEAR(game.clear_ticks, STAGE_CLEAR_SECONDS * TICKS_PER_SECOND, 1.0);
    CHECK(game.deaths == 0 && game.levels_completed == 0);
    game_free(&game);
}

static void test_the_fade_comes_only_at_the_end_of_the_finish(void)
{
    Game game;
    memset(&game, 0, sizeof game);
    CHECK(!game_stage_cleared(&game) && !game_stage_over(&game));
    CHECK(game_stage_fade(&game) == 0.0f);
    game_finish_stage(&game);
    CHECK(game.clear_ticks == 1);
    game_finish_stage(&game);                                /* once only */
    CHECK(game.clear_ticks == 1);
    float fade = 0.0f;
    for (game.clear_ticks = 1; game.clear_ticks <= 200; game.clear_ticks++) {
        CHECK(game_stage_fade(&game) >= fade);
        fade = game_stage_fade(&game);
    }
    game.clear_ticks = 1;
    CHECK(game_stage_fade(&game) == 0.0f);
    game.clear_ticks = (int)(STAGE_CLEAR_SECONDS * TICKS_PER_SECOND + 0.5f);
    CHECK(game_stage_fade(&game) == 1.0f && game_stage_over(&game));
    game.clear_ticks--;
    CHECK(!game_stage_over(&game));
    /* No hop in the first moments, then one every period. */
    game.clear_ticks = 1;
    CHECK(game_clear_input(&game).held == 0u);
}

static void test_nothing_can_hurt_him_once_the_stage_is_won(void)
{
    const StageList list = stage_list();
    const Stage *stage = stage_at(&list, 0);
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, stage, 1u));
    stand_before_the_pole(&game);
    CHECK(tick_until_up(&game, BUTTON_RIGHT, &game.clear_ticks, 30));

    /* Off the edge of the world: no fall, no death, no new run. */
    game.player.body.pos.y = tilemap_pixel_height(&game.map) + 200.0f;
    tick(&game, 0, 5);
    CHECK(game.deaths == 0);
    CHECK(game.player.body.pos.y > tilemap_pixel_height(&game.map));
    game_free(&game);
}

static void test_a_stage_that_is_given_nothing_cannot_start(void)
{
    Game game;
    CHECK(!game_init_stage(&game, VIEW_W, NULL, 1u));
}


static void test_when_the_next_level_cannot_be_built_the_same_one_is_played_again(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    Game first;
    CHECK(game_init(&first, VIEW_W, 21, &params));
    stand_before_the_pole(&game);
    alloc_fail_nth(0);                                  /* the very next allocation fails: the new level's */
    CHECK(tick_until_up(&game, BUTTON_RIGHT, &game.levels_completed, 30));
    CHECK(alloc_fail_done() == 1);
    CHECK(game.levels_completed == 1);                  /* it still counts as a level won... */
    CHECK(game.seed == 21 && maps_equal(&game.map, &first.map));   /* ...and he plays this one again */
    game_free(&game);
    game_free(&first);
}

static void test_with_no_ground_anywhere_he_comes_back_at_the_start(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    for (int col = 0; col < game.map.cols; col++) {     /* a level of nothing but air */
        for (int row = 0; row < game.map.rows; row++) {
            tilemap_set(&game.map, col, row, TILE_EMPTY);
        }
    }
    game_begin_fall(&game);
    CHECK(game.respawn_feet.x == game.spawn.x && game.respawn_feet.y == game.spawn.y);
    game_free(&game);
}

static void test_the_ground_he_stood_on_at_the_edge_of_the_world_is_not_the_landing(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    const Vec2 feet = game.safe_feet;
    game.safe_feet = (Vec2){ 2.0f, feet.y };            /* the very edge of the world */
    game_begin_fall(&game);
    CHECK(game.respawn_feet.x >= 1.0f + PLAYER_WIDTH / 2.0f);   /* he is not put half outside it */
    game_free(&game);
}

static void test_a_boomerang_with_no_ground_in_reach_stands_where_it_was_taken(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    for (int col = 0; col < game.map.cols; col++) {     /* a level of nothing but air: no bank beside any pit */
        for (int row = 0; row < game.map.rows; row++) {
            tilemap_set(&game.map, col, row, TILE_EMPTY);
        }
    }
    game.player.has_boomerang = true;
    game.boomerang_item.active = false;
    const Vec2 in_the_air = { 50.0f, 40.0f };           /* no stone beneath it, nor anywhere near */
    game.boomerang_item.base = in_the_air;
    game_begin_fall(&game);
    CHECK(game.boomerang_item.active);
    CHECK_NEAR(game.boomerang_item.base.x, in_the_air.x, 0.001);
    CHECK_NEAR(game.boomerang_item.base.y, in_the_air.y, 0.001);
    game_free(&game);
}

static void test_a_boomerang_with_no_ground_by_the_pit_but_a_stone_beside_its_home_goes_there(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 21, &params));
    for (int col = 0; col < game.map.cols; col++) {     /* nothing but air... */
        for (int row = 0; row < game.map.rows; row++) {
            tilemap_set(&game.map, col, row, TILE_EMPTY);
        }
    }
    const int home_col = 10;
    const int floor_row = game.map.rows - 2;
    for (int col = home_col - 3; col <= home_col + 3; col++) {      /* ...but a small island where the boomerang was taken from */
        tilemap_set(&game.map, col, floor_row, TILE_GROUND);
    }
    const Vec2 home = { ((float)home_col + 0.5f) * (float)TILE_SIZE, (float)(floor_row * TILE_SIZE) };
    CHECK(canes_add(&game.canes, home, false));         /* a cane stands on its spot, swapped for it */
    game.boomerang_item.active = false;
    game.boomerang_item.base = home;
    game.player.has_boomerang = true;
    game.player.body.pos.x = (float)((home_col + ITEM_PIT_REACH_COLS + 20) * TILE_SIZE);    /* he falls far out of reach of any bank */
    game_begin_fall(&game);
    CHECK(game.boomerang_item.active && !game.player.has_boomerang);
    CHECK(fabsf(game.boomerang_item.base.x - home.x) >= (float)TILE_SIZE * 0.75f);   /* beside the cane, on the island */
    CHECK(fabsf(game.boomerang_item.base.x - home.x) <= (float)(4 * TILE_SIZE));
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
    test_the_boomerang_reappears_on_the_ground_nearest_the_pit_he_fell_in();
    test_he_comes_down_where_the_air_is_open();
    test_he_can_fall_again_and_again();
    test_a_broken_present_throws_out_coins();
    test_walking_past_a_coin_takes_it_and_adds_to_the_money();
    test_a_coin_that_is_high_above_him_stays_where_it_is();
    test_money_and_coins_go_on_through_a_fall_and_money_through_a_level();
    test_reaching_the_goal_starts_a_different_level();
    test_what_he_carries_goes_with_him_to_the_next_level();
    test_the_test_room_has_no_goal_and_brings_him_back();
    test_distant_snowballs_are_removed();
    test_a_stage_is_one_level_of_its_kind_and_does_not_start_another();
    test_a_won_stage_takes_the_hands_off_the_controls_and_hops_for_joy();
    test_the_fade_comes_only_at_the_end_of_the_finish();
    test_nothing_can_hurt_him_once_the_stage_is_won();
    test_a_stage_that_is_given_nothing_cannot_start();
    test_when_the_next_level_cannot_be_built_the_same_one_is_played_again();
    test_with_no_ground_anywhere_he_comes_back_at_the_start();
    test_the_ground_he_stood_on_at_the_edge_of_the_world_is_not_the_landing();
    test_a_boomerang_with_no_ground_in_reach_stands_where_it_was_taken();
    test_a_boomerang_with_no_ground_by_the_pit_but_a_stone_beside_its_home_goes_there();
}
