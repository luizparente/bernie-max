/*
 * test_lava_spit.c - The fire the cave's lakes throw up (world/lava_spit.h, world/game_lava_spits.h), what is heard and
 * seen of it, and the wide lava fields that are crossed on stones (world/level_hazards.c).
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/game_lava.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

static const Stage *cave_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "ember-caverns"));
}

static void test_a_spit_goes_up_slows_turns_and_falls_back_into_the_lake(void)
{
    LavaSpitField field;
    lava_spits_clear(&field, 5u);
    CHECK(field.launches == 0 && lava_spits_touching(&field, (Rect){ 0.0f, 0.0f, 9999.0f, 9999.0f }) == -1);
    CHECK(lava_spits_launch(&field, 100.0f, 1.0f, 1.0f));
    CHECK(field.launches == 1 && fabsf(field.last_x - 100.0f) < 0.01f);
    const LavaSpit *spit = &field.items[0];
    CHECK(spit->active && fabsf(spit->vel.y + LAVA_SPIT_SPEED_MAX) < 0.01f && fabsf(spit->vel.x - LAVA_SPIT_DRIFT) < 0.01f);
    float top = spit->pos.y;
    int ticks = 0;
    while (spit->active && ticks < 600) {
        lava_spits_update(&field);
        top = spit->pos.y < top ? spit->pos.y : top;
        ticks++;
    }
    CHECK(!spit->active && ticks > 30 && ticks < 120);                  /* it came back down into the lake */
    const float apex = LAVA_SURFACE_Y - LAVA_SPIT_SIZE - top;
    CHECK(fabsf(apex - LAVA_SPIT_SPEED_MAX * LAVA_SPIT_SPEED_MAX / (2.0f * LAVA_SPIT_GRAVITY)) < 3.0f);
    CHECK(apex > 90.0f);
    /* The slowest and the drift to the left. */
    CHECK(lava_spits_launch(&field, 50.0f, 0.0f, -1.0f));
    CHECK(fabsf(field.items[0].vel.y + LAVA_SPIT_SPEED_MIN) < 0.01f && field.items[0].vel.x < 0.0f);
    /* A touch is found where it is. */
    const Rect box = lava_spit_rect(&field.items[0]);
    CHECK(lava_spits_touching(&field, box) == 0);
    CHECK(lava_spits_touching(&field, (Rect){ box.x + 50.0f, box.y, 4.0f, 4.0f }) == -1);
    /* Full: no room for one more. */
    for (int i = 0; i < MAX_LAVA_SPITS - 1; i++) {
        CHECK(lava_spits_launch(&field, 10.0f * (float)i, 0.5f, 0.0f));
    }
    CHECK(!lava_spits_launch(&field, 1.0f, 0.5f, 0.0f));
    lava_spits_clear(&field, 5u);
    CHECK(field.launches == 0 && !field.items[0].active);
}

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
} Rig;

static void rig_tick(Rig *rig)
{
    input_update(&rig->input, 0u);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    fx_update(&rig->fx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
}

static int first_lake(const TileMap *map)
{
    int col = 0;
    while (col < map->cols && !lava_in_column(map, col)) {
        col++;
    }
    return col;
}

static void test_lakes_on_screen_throw_fire_up_from_lava_only_and_it_is_heard_and_seen(void)
{
    Rig rig;
    memset(&rig, 0, sizeof rig);
    CHECK(game_init_stage(&rig.game, VIEW_W, cave_stage(), 7u));
    sfx_init(&rig.sfx, 1);
    fx_init(&rig.fx, VIEW_W, 1);
    const int col = first_lake(&rig.game.map);
    CHECK(col < rig.game.map.cols);
    game_place_player(&rig.game, (Vec2){ (float)(col * TILE_SIZE) - 12.0f, (float)((rig.game.map.rows - 2) * TILE_SIZE) }, FACING_RIGHT);
    int seen_flying = 0;
    for (int i = 0; i < 20 * TICKS_PER_SECOND; i++) {
        rig_tick(&rig);
        for (int s = 0; s < MAX_LAVA_SPITS; s++) {
            const LavaSpit *spit = &rig.game.lava_spits.items[s];
            seen_flying += spit->active ? 1 : 0;
        }
    }
    CHECK(rig.game.lava_spits.launches >= 5 && seen_flying > 50);
    CHECK(rig.heard[SOUND_LAVA_SPIT] == rig.game.lava_spits.launches);
    CHECK(rig.fx.last_lava_spits == rig.game.lava_spits.launches);
    CHECK(lava_in_column(&rig.game.map, (int)(rig.game.lava_spits.last_x / (float)TILE_SIZE)));   /* from a lake, never from the floor */
    game_free(&rig.game);

    /* In the forest (and in the house) there is nothing to throw. */
    memset(&rig, 0, sizeof rig);
    CHECK(game_init_test_room(&rig.game, VIEW_W));
    sfx_init(&rig.sfx, 1);
    fx_init(&rig.fx, VIEW_W, 1);
    for (int i = 0; i < 10 * TICKS_PER_SECOND; i++) {
        rig_tick(&rig);
    }
    CHECK(rig.game.lava_spits.launches == 0 && rig.heard[SOUND_LAVA_SPIT] == 0);
    game_free(&rig.game);
}

static void test_two_throws_are_never_closer_than_a_second_so_there_is_always_a_window_to_cross(void)
{
    Rig rig;
    memset(&rig, 0, sizeof rig);
    CHECK(game_init_stage(&rig.game, VIEW_W, cave_stage(), 7u));
    sfx_init(&rig.sfx, 1);
    fx_init(&rig.fx, VIEW_W, 1);
    const int col = first_lake(&rig.game.map);
    game_place_player(&rig.game, (Vec2){ (float)(col * TILE_SIZE) - 12.0f, (float)((rig.game.map.rows - 2) * TILE_SIZE) }, FACING_RIGHT);
    rig.game.player.invulnerable_timer = 999.0f;
    rig.game.lava_spits.percent = 100;                      /* it would throw one every tick, if it were let */
    int last_tick = -1000;
    int closest = 1 << 30;
    int throws = 0;
    for (int i = 0; i < 30 * TICKS_PER_SECOND; i++) {
        const int before = rig.game.lava_spits.launches;
        rig_tick(&rig);
        if (rig.game.lava_spits.launches > before) {
            closest = i - last_tick < closest ? i - last_tick : closest;
            last_tick = i;
            throws++;
        }
    }
    CHECK(throws >= 25 && closest >= (int)LAVA_SPIT_MIN_GAP * TICKS_PER_SECOND);
    CHECK(closest == (int)LAVA_SPIT_MIN_GAP * TICKS_PER_SECOND);        /* and as soon as it is over, the next goes */
    game_free(&rig.game);
}

static void test_a_spit_that_touches_him_shoves_him_away_from_it_and_the_same_seed_throws_the_same(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, cave_stage(), 7u));
    const float floor_y = (float)((game.map.rows - 2) * TILE_SIZE);
    const float mid = 20.0f * (float)TILE_SIZE;
    for (int side = -1; side <= 1; side++) {            /* a spit on his left, on his right, and dead centre */
        game_place_player(&game, (Vec2){ mid, floor_y }, FACING_RIGHT);
        game.player.invulnerable_timer = 0.0f;
        game.lava_spits.items[0] = (LavaSpit){ true, { mid - LAVA_SPIT_SIZE / 2.0f + (float)side * 4.0f, floor_y - 14.0f }, { 0.0f, 0.0f }, 0.0f };
        Input input = { 0 };
        input_update(&input, 0u);
        game_update(&game, &input);
        CHECK(game.player.invulnerable_timer > 0.5f);   /* hurt */
        CHECK(side == 0 || (side < 0 ? game.player.body.vel.x > 0.0f : game.player.body.vel.x < 0.0f));
        lava_spits_clear(&game.lava_spits, 1u);
    }
    /* Out of his reach, nothing happens. */
    game_place_player(&game, (Vec2){ mid, floor_y }, FACING_RIGHT);
    game.player.invulnerable_timer = 0.0f;
    game.lava_spits.items[0] = (LavaSpit){ true, { mid + 100.0f, floor_y - 100.0f }, { 0.0f, 0.0f }, 0.0f };
    Input input = { 0 };
    input_update(&input, 0u);
    game_update(&game, &input);
    CHECK(game.player.invulnerable_timer < 0.01f);
    game_free(&game);

    Game a;
    Game b;
    CHECK(game_init_stage(&a, VIEW_W, cave_stage(), 9u) && game_init_stage(&b, VIEW_W, cave_stage(), 9u));
    const int col = first_lake(&a.map);
    game_place_player(&a, (Vec2){ (float)(col * TILE_SIZE) - 12.0f, floor_y }, FACING_RIGHT);
    game_place_player(&b, (Vec2){ (float)(col * TILE_SIZE) - 12.0f, floor_y }, FACING_RIGHT);
    for (int i = 0; i < 600; i++) {
        input_update(&input, 0u);
        game_update(&a, &input);
        game_update(&b, &input);
    }
    CHECK(a.lava_spits.launches == b.lava_spits.launches && a.lava_spits.launches > 0);
    CHECK(fabsf(a.lava_spits.last_x - b.lava_spits.last_x) < 0.001f);
    game_free(&a);
    game_free(&b);
}

/* The widest run of lava columns starting at `col`, and the number of brick stones standing in it. */
static int lake_width(const TileMap *map, int col)
{
    int width = 0;
    while (lava_in_column(map, col + width)) {
        width++;
    }
    return width;
}

/* The invariants of one wide field of `width` lava columns from `col`: stones that are doubles, gaps that are doubles at the least and jumpable; returns the stones. */
static int check_wide_field(const TileMap *map, int col, int width, int row, const LevelParams *params)
{
    int stones = 0;
    int since = 0;                                       /* columns since the last stone or the bank */
    int run = 0;                                         /* columns of the stone being walked over */
    for (int c = col; c < col + width; c++) {
        const TileType tile = tilemap_get(map, c, row);
        CHECK(tilemap_get(map, c, map->rows - 2) == TILE_EMPTY);     /* nothing half sunk at the old height */
        CHECK((float)((row + 1) * TILE_SIZE) <= LAVA_SURFACE_Y);                 /* a stone's foot is above the lava */
        CHECK(tile == TILE_BRICK || tile == TILE_EMPTY);                         /* no present in the way: only bricks */
        if (tile == TILE_BRICK) {
            if (run == 0) {
                stones++;
                CHECK(since >= LAVA_GAP_FLOOR_COLS);     /* the gap before a stone is a double at the least */
            }
            run++;
            since = 0;
        } else {
            if (run > 0) {
                CHECK(run == LAVA_STONE_COLS);           /* every stone is a double, never a single */
            }
            run = 0;
            since++;
        }
        CHECK(since <= params->lava_gap_max_cols);        /* every gap is one he can jump */
    }
    CHECK(run == 0 || run == LAVA_STONE_COLS);           /* a stone at the far bank is a double too */
    CHECK(since == 0 || since >= LAVA_GAP_FLOOR_COLS);   /* and so is what is left to the bank: nothing, or two or more */
    return stones;
}

static void test_the_cave_has_many_lakes_and_a_few_wide_fields_crossed_on_stones(void)
{
    int wide = 0;
    int stones = 0;
    int lakes_cave = 0;
    int lakes_forest = 0;
    for (uint32_t seed = 1; seed <= 12; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_CAVE, (float)(seed % 3) / 2.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 101u));
        const int row = level.map.rows - 2 - LAVA_STONE_RISE_ROWS;  /* the stones stand a row above the floor: clear of the lava */
        for (int col = 0; col < level.map.cols;) {
            if (!lava_in_column(&level.map, col)) {
                col++;
                continue;
            }
            const int width = lake_width(&level.map, col);
            lakes_cave++;
            if (width > level_limit_pit_cols()) {
                wide++;
                stones += check_wide_field(&level.map, col, width, row, &params);
            }
            col += width;
        }
        level_free(&level);

        const LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, (float)(seed % 3) / 2.0f);
        CHECK(level_generate(&level, &forest, seed * 101u));
        for (int col = 0; col < level.map.cols; col++) {
            lakes_forest += !tilemap_is_solid(&level.map, col, level.map.rows - 1) ? 1 : 0;
        }
        level_free(&level);
    }
    CHECK(wide >= 12 && stones >= 3 * wide);       /* a few per level, each with stepping stones */
    CHECK(lakes_cave >= 12 * 20);                                   /* and way more lakes than before (about 40 a level at 1700 tiles, 20 at LEVEL_LENGTH_COLS = 850) */
    CHECK(lakes_forest > 0);
}

static void test_the_wide_fields_are_a_cave_thing_and_the_knobs_are_kept_in_range(void)
{
    LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, 1.0f);
    forest.lava_field_weight = 9;
    level_params_sanitize(&forest);
    CHECK(forest.lava_field_weight == 0);
    LevelParams cave = level_params_for_theme(LEVEL_THEME_CAVE, 1.0f);
    cave.lava_field_min_cols = 1;
    cave.lava_field_max_cols = 999;
    cave.lava_gap_min_cols = 50;
    cave.lava_gap_max_cols = 50;
    level_params_sanitize(&cave);
    CHECK(cave.lava_field_weight > 0);
    CHECK(cave.lava_field_min_cols > level_limit_pit_cols() && cave.lava_field_max_cols <= MAX_LAVA_FIELD_COLS);
    CHECK(cave.lava_gap_max_cols <= level_limit_pit_cols() && cave.lava_gap_min_cols >= LAVA_GAP_FLOOR_COLS && cave.lava_gap_min_cols < cave.lava_gap_max_cols);
    cave.lava_gap_min_cols = 1;                                  /* a gap under a double is raised to two */
    cave.lava_gap_max_cols = 1;
    level_params_sanitize(&cave);
    CHECK(cave.lava_gap_min_cols == LAVA_GAP_FLOOR_COLS && cave.lava_gap_max_cols > cave.lava_gap_min_cols);
}

/* Every length of field and every pair of gap limits the cave can ask for: stones are doubles, no gap is narrower than two (the last one
 * included), and no jump is longer than the limit. */
static void test_every_wide_field_is_crossed_on_doubles_with_gaps_of_two_or_more(void)
{
    int fields = 0;
    for (int gap_max = LAVA_GAP_FLOOR_COLS + 1; gap_max <= level_limit_pit_cols(); gap_max++) {
        for (int cols = level_limit_pit_cols() + 2; cols <= MAX_LAVA_FIELD_COLS; cols++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_CAVE, 1.0f);
            params.lava_field_weight = 40;
            params.lava_field_min_cols = cols;
            params.lava_field_max_cols = cols;
            params.lava_gap_min_cols = LAVA_GAP_FLOOR_COLS;
            params.lava_gap_max_cols = gap_max;
            level_params_sanitize(&params);
            for (uint32_t seed = 1; seed <= 6; seed++) {
                Level level;
                CHECK(level_generate(&level, &params, seed * 977u + (uint32_t)cols));
                const int row = level.map.rows - 2 - LAVA_STONE_RISE_ROWS;
                for (int col = 0; col < level.map.cols;) {
                    const int width = lake_width(&level.map, col);
                    if (width == cols) {
                        fields++;
                        CHECK(check_wide_field(&level.map, col, width, row, &params) >= 1);
                    }
                    col += width > 0 ? width : 1;
                }
                level_free(&level);
            }
        }
    }
    CHECK(fields >= 100);
}

void test_lava_spit(void)
{
    test_a_spit_goes_up_slows_turns_and_falls_back_into_the_lake();
    test_lakes_on_screen_throw_fire_up_from_lava_only_and_it_is_heard_and_seen();
    test_two_throws_are_never_closer_than_a_second_so_there_is_always_a_window_to_cross();
    test_a_spit_that_touches_him_shoves_him_away_from_it_and_the_same_seed_throws_the_same();
    test_the_cave_has_many_lakes_and_a_few_wide_fields_crossed_on_stones();
    test_the_wide_fields_are_a_cave_thing_and_the_knobs_are_kept_in_range();
    test_every_wide_field_is_crossed_on_doubles_with_gaps_of_two_or_more();
}
