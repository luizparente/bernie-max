#include <math.h>
#include <string.h>

#include "items/candycane.h"
#include "core/config.h"
#include "world/game.h"
#include "world/levelgen.h"
#include "test.h"
#include "core/tuning.h"

#define SEEDS 12

static Level make_level(uint32_t seed)
{
    Level level;
    const LevelParams params = level_params_for_difficulty(0.5f);
    CHECK(level_generate(&level, &params, seed));
    return level;
}

static void test_a_cane_stands_where_it_is_put(void)
{
    CaneField canes;
    canes_clear(&canes);
    CHECK(canes_count(&canes) == 0);
    CHECK(canes_add(&canes, (Vec2){ 100.0f, 192.0f }, false));
    CHECK(canes_add(&canes, (Vec2){ 300.0f, 192.0f }, true));
    CHECK(canes_count(&canes) == 2);

    const Rect box = cane_rect(&canes.items[0]);
    CHECK_NEAR(box.x + box.w / 2.0f, 100.0, 0.001);
    CHECK_NEAR(box.y + box.h, 192.0, 0.001);            /* stands on the snow */
    CHECK_NEAR(box.h, CANE_HEIGHT, 0.001);
}

static void test_standing_in_front_of_a_cane(void)
{
    CaneField canes;
    canes_clear(&canes);
    canes_add(&canes, (Vec2){ 100.0f, 192.0f }, false);
    canes_add(&canes, (Vec2){ 110.0f, 192.0f }, false);

    const Rect on_it = { 94.0f, 170.0f, 12.0f, 22.0f };
    CHECK(canes_touching(&canes, on_it) == 0);          /* the closer one */
    const Rect between = { 99.0f, 170.0f, 12.0f, 22.0f };
    CHECK(canes_touching(&canes, between) >= 0);
    const Rect beside = { 40.0f, 170.0f, 12.0f, 22.0f };
    CHECK(canes_touching(&canes, beside) == -1);
    const Rect above = { 94.0f, 100.0f, 12.0f, 22.0f };  /* in the air over it */
    CHECK(canes_touching(&canes, above) == -1);

    canes_take(&canes, 0);                              /* taken ones are gone */
    CHECK(canes_count(&canes) == 1);
    CHECK(canes_touching(&canes, on_it) == 1);
    canes_take(&canes, 1);
    CHECK(canes_touching(&canes, on_it) == -1);
    canes_take(&canes, -1);                             /* bad indexes are safe */
    canes_take(&canes, MAX_CANES);
}

static void test_the_field_has_a_limit(void)
{
    CaneField canes;
    canes_clear(&canes);
    for (int i = 0; i < MAX_CANES; i++) {
        CHECK(canes_add(&canes, (Vec2){ (float)i, 192.0f }, false));
    }
    CHECK(!canes_add(&canes, (Vec2){ 0.0f, 192.0f }, false));
}

static void test_every_level_has_canes_every_now_and_then(void)
{
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level = make_level(seed);
        const int count = canes_count(&level.canes);
        CHECK(count >= 12);
        CHECK(count <= MAX_CANES);
        /* "Now and then": nowhere near one per tile, nowhere near none. */
        CHECK(count * CANE_GAP_MIN_COLS <= level.map.cols);
        level_free(&level);
    }
}

static void test_canes_stand_on_open_flat_snow_and_are_spaced_out(void)
{
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level = make_level(seed);
        float previous_x = -1e9f;
        for (int i = 0; i < MAX_CANES; i++) {
            const Cane *cane = &level.canes.items[i];
            if (!cane->active) {
                continue;
            }
            const int col = (int)floorf(cane->base.x / (float)TILE_SIZE);
            const int row = (int)floorf(cane->base.y / (float)TILE_SIZE);
            CHECK(tilemap_get(&level.map, col, row) == TILE_GROUND);
            CHECK(tilemap_is_snowy(&level.map, col, row));
            for (int dc = -1; dc <= 1; dc++) {
                CHECK(tilemap_get(&level.map, col + dc, row) == TILE_GROUND);
                for (int up = 1; up <= 3; up++) {
                    CHECK(tilemap_get(&level.map, col + dc, row - up) ==
                          TILE_EMPTY);
                }
            }
            CHECK(cane->base.x - previous_x >=
                  (float)(CANE_GAP_MIN_COLS - 1) * (float)TILE_SIZE);
            previous_x = cane->base.x;
            /* Clear of the spawn and the goal. */
            CHECK(col >= CANE_EDGE_MARGIN_COLS);
            CHECK(col <= level.goal_col - CANE_EDGE_MARGIN_COLS + 1);
        }
        level_free(&level);
    }
}

static void test_canes_lean_a_random_angle_either_way(void)
{
    int left = 0, right = 0, upright = 0;
    float biggest = 0.0f;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level = make_level(seed);
        for (int i = 0; i < MAX_CANES; i++) {
            const Cane *cane = &level.canes.items[i];
            if (!cane->active) {
                continue;
            }
            CHECK(cane->tilt >= -CANE_MAX_TILT_DEGREES);
            CHECK(cane->tilt <= CANE_MAX_TILT_DEGREES);
            left += cane->tilt < -1.0f;
            right += cane->tilt > 1.0f;
            upright += fabsf(cane->tilt) <= 1.0f;
            biggest = fmaxf(biggest, fabsf(cane->tilt));
        }
        level_free(&level);
    }
    CHECK(left > 20 && right > 20);             /* both ways, about as often */
    CHECK(fabsf((float)(left - right)) < 0.4f * (float)(left + right));
    CHECK(upright > 0);                         /* near-straight ones too */
    CHECK(biggest > 12.0f);                     /* and ones that really lean */
}

static void test_a_cane_put_by_hand_stands_straight_or_as_told(void)
{
    CaneField canes;
    canes_clear(&canes);
    CHECK(canes_add(&canes, (Vec2){ 10.0f, 192.0f }, false));
    CHECK(canes_add_tilted(&canes, (Vec2){ 50.0f, 192.0f }, false, -9.0f));
    CHECK(canes_add_tilted(&canes, (Vec2){ 90.0f, 192.0f }, true, 400.0f));
    CHECK(canes_add_tilted(&canes, (Vec2){ 130.0f, 192.0f }, true, -400.0f));
    CHECK_NEAR(canes.items[0].tilt, 0.0, 0.0001);
    CHECK_NEAR(canes.items[1].tilt, -9.0, 0.0001);
    CHECK_NEAR(canes.items[2].tilt, CANE_MAX_TILT_DEGREES, 0.0001);     /* clamped */
    CHECK_NEAR(canes.items[3].tilt, -CANE_MAX_TILT_DEGREES, 0.0001);
}

static void test_the_same_seed_plants_the_same_canes(void)
{
    Level a = make_level(7);
    Level b = make_level(7);
    Level c = make_level(8);
    CHECK(memcmp(&a.canes, &b.canes, sizeof a.canes) == 0);
    CHECK(memcmp(&a.canes, &c.canes, sizeof a.canes) != 0);
    level_free(&a);
    level_free(&b);
    level_free(&c);
}

static void test_canes_never_change_the_shape_of_a_level(void)
{
    /* They come from a random stream of their own and only add scenery. */
    Level level = make_level(5);
    CaneField again;
    const int placed = canes_place(&again, &level.map, 5,
                                   3 + CANE_EDGE_MARGIN_COLS,
                                   level.goal_col - CANE_EDGE_MARGIN_COLS);
    CHECK(placed == canes_count(&level.canes));
    CHECK(memcmp(&again, &level.canes, sizeof again) == 0);

    /* A level with nowhere flat and open gets none. */
    TileMap wall;
    CHECK(tilemap_init(&wall, 200, 14));
    for (int col = 0; col < wall.cols; col++) {
        for (int row = 0; row < wall.rows; row++) {
            tilemap_set(&wall, col, row, row % 2 ? TILE_GROUND : TILE_BRICK);
        }
    }
    CHECK(canes_place(&again, &wall, 1, 5, 190) == 0);
    tilemap_free(&wall);
    level_free(&level);
}

static void test_a_game_plays_with_its_levels_canes(void)
{
    Game game;
    const LevelParams params = level_params_for_difficulty(0.5f);
    CHECK(game_init(&game, 480, 9, &params));
    Level level;
    CHECK(level_generate(&level, &game.params, game.seed));
    CHECK(canes_count(&game.canes) > 0);
    CHECK(memcmp(&game.canes, &level.canes, sizeof game.canes) == 0);
    level_free(&level);
    game_free(&game);

    /* The test room has its one cane, away from the spawn. */
    CHECK(game_init_test_room(&game, 480));
    CHECK(canes_count(&game.canes) == 1);
    CHECK(canes_touching(&game.canes, (Rect){ game.player.body.pos.x,
                                              game.player.body.pos.y,
                                              game.player.body.size.x,
                                              game.player.body.size.y }) == -1);
    game_free(&game);
}

static void test_the_slot_to_avoid_is_used_only_when_it_is_the_last_one_free(void)
{
    CaneField canes;
    canes_clear(&canes);
    for (int i = 0; i < MAX_CANES; i++) {
        CHECK(canes_plant(&canes, (Vec2){ (float)i * 20.0f, 100.0f }, false, 0.0f, 0, -1) == i);
    }
    canes.items[3].active = false;
    CHECK(canes_plant(&canes, (Vec2){ 5.0f, 100.0f }, false, 0.0f, 0, 3) == 3);   /* the only one left */
    CHECK(canes_plant(&canes, (Vec2){ 5.0f, 100.0f }, false, 0.0f, 0, 3) == -1);  /* now full */

    canes.items[3].active = false;
    canes.items[7].active = false;
    CHECK(canes_plant(&canes, (Vec2){ 5.0f, 100.0f }, false, 0.0f, 0, 3) == 7);   /* it prefers another */
}

void test_candycane(void)
{
    test_a_cane_stands_where_it_is_put();
    test_standing_in_front_of_a_cane();
    test_the_field_has_a_limit();
    test_every_level_has_canes_every_now_and_then();
    test_canes_stand_on_open_flat_snow_and_are_spaced_out();
    test_canes_lean_a_random_angle_either_way();
    test_a_cane_put_by_hand_stands_straight_or_as_told();
    test_the_same_seed_plants_the_same_canes();
    test_canes_never_change_the_shape_of_a_level();
    test_a_game_plays_with_its_levels_canes();
    test_the_slot_to_avoid_is_used_only_when_it_is_the_last_one_free();
}
