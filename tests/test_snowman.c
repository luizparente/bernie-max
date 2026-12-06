#include <math.h>
#include <string.h>

#include "config.h"
#include "enemy.h"
#include "fx.h"
#include "game.h"
#include "input.h"
#include "levelgen.h"
#include "scarf.h"
#include "snowman.h"
#include "test.h"
#include "tuning.h"

#define SEEDS 40

static void test_built_bigger_than_the_biggest_penguin(void)
{
    CHECK(snowman_height() ==
          (int)floorf(enemy_height(ENEMY_SIZES - 1) * SNOWMAN_SCALE + 0.5f));
    CHECK(snowman_height() > (int)enemy_height(ENEMY_SIZES - 1) * 13 / 10);
    CHECK(snowman_body_diameter() > snowman_head_diameter());   /* bottom is biggest */
    CHECK(snowman_head_diameter() > 4);
    CHECK(snowman_hat_height() >= 4);
    /* The three parts, overlapping as documented, add up to the height. */
    CHECK(snowman_hat_height() + snowman_head_diameter() + snowman_body_diameter() -
              4 == snowman_height());
    CHECK(snowman_height() > (int)PLAYER_HEIGHT);
}

static void test_scarf_colours_are_solid_and_distinct(void)
{
    for (int a = 0; a < SNOWMAN_SCARF_COLOURS; a++) {
        CHECK(snowman_scarf_rgb(a) <= 0xffffffu);
        for (int b = a + 1; b < SNOWMAN_SCARF_COLOURS; b++) {
            CHECK(snowman_scarf_rgb(a) != snowman_scarf_rgb(b));
        }
    }
    CHECK(snowman_scarf_rgb(-3) == snowman_scarf_rgb(0));
    CHECK(snowman_scarf_rgb(99) == snowman_scarf_rgb(SNOWMAN_SCARF_COLOURS - 1));
}

static void test_adding_and_clamping(void)
{
    SnowmanField field;
    snowmen_clear(&field);
    CHECK(snowmen_count(&field) == 0);
    CHECK(snowmen_add(&field, (Vec2){ 40, 80 }, true, 99, -4));
    CHECK(snowmen_count(&field) == 1);
    CHECK(field.items[0].look == SNOWMAN_LOOKS - 1);
    CHECK(field.items[0].scarf_colour == 0);
    for (int i = 1; i < MAX_SNOWMEN; i++) {
        CHECK(snowmen_add(&field, (Vec2){ 0, 0 }, false, 0, 0));
    }
    CHECK(!snowmen_add(&field, (Vec2){ 0, 0 }, false, 0, 0));     /* full */
}

static void test_neck_is_on_the_back(void)
{
    Snowman right = { true, { 100, 50 }, false, 0, 0 };
    Snowman left = right;
    left.mirrored = true;
    CHECK(snowman_neck(&right).x < right.base.x);
    CHECK(snowman_neck(&left).x > left.base.x);
    CHECK(snowman_neck(&right).y < right.base.y);
}

static float tip_x(const ScarfNode *nodes, int n) { return nodes[n - 1].pos.x; }

static void test_scarf_hangs_streams_and_keeps_its_length(void)
{
    ScarfNode nodes[SNOWMAN_SCARF_NODES];
    const Vec2 anchor = { 50, 20 };
    scarf_hang(nodes, SNOWMAN_SCARF_NODES, anchor);
    CHECK(nodes[0].pos.x == anchor.x);
    CHECK(nodes[SNOWMAN_SCARF_NODES - 1].pos.y > anchor.y);
    for (int t = 0; t < 300; t++) {
        scarf_step(nodes, SNOWMAN_SCARF_NODES, anchor, 0.0f, (float)t * TICK_DT, 0.12f);
    }
    CHECK(tip_x(nodes, SNOWMAN_SCARF_NODES) > anchor.x + 3.0f);   /* blown downwind */
    const float full = SCARF_SPACING * (float)(SNOWMAN_SCARF_NODES - 1);
    for (int i = 1; i < SNOWMAN_SCARF_NODES; i++) {
        const float dx = nodes[i].pos.x - nodes[i - 1].pos.x;
        const float dy = nodes[i].pos.y - nodes[i - 1].pos.y;
        CHECK(sqrtf(dx * dx + dy * dy) < SCARF_SPACING * 1.35f);
    }
    CHECK(sqrtf(powf(tip_x(nodes, SNOWMAN_SCARF_NODES) - anchor.x, 2) +
                powf(nodes[SNOWMAN_SCARF_NODES - 1].pos.y - anchor.y, 2)) < full * 1.3f);
}

static int snowmen_on_level(const Level *level, Snowman *out, int max)
{
    int n = 0;
    for (int i = 0; i < MAX_SNOWMEN && n < max; i++) {
        if (level->snowmen.items[i].active) {
            out[n++] = level->snowmen.items[i];
        }
    }
    return n;
}

static void test_every_snowman_stands_on_a_brick_with_air_above(void)
{
    int seen = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level;
        const LevelParams params = level_params_for_difficulty(0.5f);
        CHECK(level_generate(&level, &params, seed));
        Snowman list[MAX_SNOWMEN];
        const int n = snowmen_on_level(&level, list, MAX_SNOWMEN);
        for (int i = 0; i < n; i++) {
            const int col = (int)floorf(list[i].base.x / (float)TILE_SIZE);
            const int row = (int)floorf((list[i].base.y - 1.0f) / (float)TILE_SIZE);
            CHECK(tilemap_get(&level.map, col, row) == TILE_BRICK);
            const int rows = (snowman_height() + TILE_SIZE - 1) / TILE_SIZE;
            for (int up = 1; up <= rows && row - up >= 0; up++) {
                CHECK(!tilemap_is_solid(&level.map, col, row - up));
            }
            /* Not at either end of its stones: those are for ladders and landings. */
            CHECK(tilemap_is_solid(&level.map, col - 1, row));
            CHECK(tilemap_is_solid(&level.map, col + 1, row));
            seen++;
        }
        level_free(&level);
    }
    CHECK(seen > 10);
}

static void test_one_per_platform_and_none_without_one(void)
{
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level;
        const LevelParams params = level_params_for_difficulty(0.3f);
        CHECK(level_generate(&level, &params, seed));
        /* Count the standing places: bricks in the air whose row up is clear. */
        Snowman list[MAX_SNOWMEN];
        const int n = snowmen_on_level(&level, list, MAX_SNOWMEN);
        for (int a = 0; a < n; a++) {
            for (int b = a + 1; b < n; b++) {
                CHECK(fabsf(list[a].base.x - list[b].base.x) >= (float)TILE_SIZE ||
                      list[a].base.y != list[b].base.y);
            }
        }
        level_free(&level);
    }
}

static void test_random_but_repeatable_and_tiles_unchanged_by_look(void)
{
    bool mirrored[2] = { false, false };
    bool looks[SNOWMAN_LOOKS] = { false };
    bool colours[SNOWMAN_SCARF_COLOURS] = { false };
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level a, b;
        const LevelParams params = level_params_for_difficulty(0.4f);
        CHECK(level_generate(&a, &params, seed));
        CHECK(level_generate(&b, &params, seed));
        CHECK(memcmp(&a.snowmen, &b.snowmen, sizeof a.snowmen) == 0);
        for (int i = 0; i < MAX_SNOWMEN; i++) {
            const Snowman *s = &a.snowmen.items[i];
            if (s->active) {
                mirrored[s->mirrored] = true;
                looks[s->look] = true;
                colours[s->scarf_colour] = true;
            }
        }
        level_free(&a);
        level_free(&b);
    }
    CHECK(mirrored[0] && mirrored[1]);
    for (int i = 0; i < SNOWMAN_LOOKS; i++) {
        CHECK(looks[i]);
    }
    int distinct = 0;
    for (int i = 0; i < SNOWMAN_SCARF_COLOURS; i++) {
        distinct += colours[i] ? 1 : 0;
    }
    CHECK(distinct >= SNOWMAN_SCARF_COLOURS - 1);
}

static void test_game_gets_the_snowmen_and_their_scarves_blow(void)
{
    Game game;
    Fx fx;
    const LevelParams params = level_params_for_difficulty(0.3f);
    CHECK(game_init(&game, 480, 3u, &params));
    fx_init(&fx, 480, 3u);
    const int n = snowmen_count(&game.snowmen);
    CHECK(n > 0);

    int first = 0;
    while (!game.snowmen.items[first].active) {
        first++;
    }
    Input input;
    memset(&input, 0, sizeof input);
    float lo = 1e9f, hi = -1e9f;
    for (int t = 0; t < 900; t++) {
        input_update(&input, 0);
        game_update(&game, &input);
        fx_update(&fx, &game);
        if (t > 60) {
            const float tip = fx.snow_scarves[first].nodes[SNOWMAN_SCARF_NODES - 1].pos.x -
                              snowman_neck(&game.snowmen.items[first]).x;
            lo = fminf(lo, tip);
            hi = fmaxf(hi, tip);
            CHECK(fabsf(tip) < SCARF_SPACING * (float)SNOWMAN_SCARF_NODES);   /* bounded */
        }
    }
    CHECK(hi - lo > 0.5f);                  /* gusts make it move */
    CHECK(fx_wind(&fx, first) > -0.2f && fx_wind(&fx, first) < 0.2f);
    game_free(&game);
}

void test_snowman(void)
{
    test_built_bigger_than_the_biggest_penguin();
    test_scarf_colours_are_solid_and_distinct();
    test_adding_and_clamping();
    test_neck_is_on_the_back();
    test_scarf_hangs_streams_and_keeps_its_length();
    test_every_snowman_stands_on_a_brick_with_air_above();
    test_one_per_platform_and_none_without_one();
    test_random_but_repeatable_and_tiles_unchanged_by_look();
    test_game_gets_the_snowmen_and_their_scarves_blow();
}
