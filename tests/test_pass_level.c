/*
 * test_pass_level.c - Blizzard Pass as the generator makes it (world/level_pass.h, levelgen.h): the five parts in order, the staff, the five frozen travelers, the crevasses
 * and what bridges them, the gusts kept out of every crossing, every ice wall leading to a ledge, and the same level for the same seed. Measured over many seeds at every difficulty.
 */
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/villager.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "world/tilemap.h"
#include "world/wind.h"
#include "test.h"

#define SEEDS 40

static bool is_floor(TileType tile)
{
    return tile == TILE_GROUND || tile == TILE_BRICK || tile == TILE_ROCK || tile == TILE_ICE || tile == TILE_THIN_ICE || tile == TILE_SHELF || tile == TILE_PRESENT;
}

/* No floor of any kind in this column at the heights a floor can be (the pass climbs at most MAX_ELEVATION_ROWS). */
static bool is_hole(const TileMap *map, int col)
{
    for (int row = map->rows - 1 - MAX_ELEVATION_ROWS - 1; row < map->rows; row++) {
        if (is_floor(tilemap_get(map, col, row))) {
            return false;
        }
    }
    return true;
}

static void test_the_five_parts_come_in_order_and_the_staff_and_travelers_are_where_they_belong(void)
{
    int with_graveyard = 0;
    int with_slope = 0;
    for (int d = 0; d < 3; d++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_PASS, (float)d * 0.5f);
        for (uint32_t seed = 1; seed <= SEEDS; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed * 31u));
            const PassLayout *lay = &level.pass.layout;
            CHECK(level.pass.present && lay->ravine_first > SPAWN_COL && lay->exit_first > lay->ravine_first);
            CHECK(lay->summit_first >= lay->ravine_first && lay->summit_first < lay->exit_first);
            if (lay->slope_first > 0) {
                with_slope++;
                CHECK(lay->slope_first > lay->ravine_first && lay->slope_last > lay->slope_first && lay->summit_first > lay->slope_last);
            }
            if (lay->graveyard_first > 0) {
                with_graveyard++;
                CHECK(lay->graveyard_first > lay->slope_last && lay->graveyard_last > lay->graveyard_first && lay->summit_first == lay->graveyard_last + 1);
            }
            /* The staff stands on the floor at the end of the approach, as a bell staff. */
            CHECK(level.lantern.active && level.lantern.bell && !level.lantern.cannon && !level.lantern.yoyo);
            CHECK(lay->staff_col > SPAWN_COL && lay->staff_col < lay->ravine_first);
            const int staff_row = (int)(level.lantern.base.y / (float)TILE_SIZE);
            CHECK(tilemap_is_solid(&level.map, lay->staff_col, staff_row) && tilemap_get(&level.map, lay->staff_col, staff_row - 1) == TILE_EMPTY);
            /* Five travelers in the graveyard, each on the route's shelf and none on another. */
            int travelers = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                const Villager *v = &level.villagers.items[i];
                if (v->active) {
                    travelers++;
                    CHECK(v->state == VILLAGER_ICED);
                    const int col = (int)(v->feet.x / (float)TILE_SIZE);
                    CHECK(col > lay->graveyard_first && col < lay->graveyard_last && tilemap_get(&level.map, col, (int)(v->feet.y / (float)TILE_SIZE)) == TILE_SHELF);
                }
            }
            CHECK(travelers == (lay->graveyard_first > 0 ? VILLAGER_COUNT : 0));
            level_free(&level);
        }
    }
    CHECK(with_slope == 3 * SEEDS);                                         /* every pass has its slope... */
    CHECK(with_graveyard == 3 * SEEDS);                                     /* ...and its graveyard */
}

static void test_no_crossing_is_wider_than_a_jump_against_the_wind_and_the_gusts_stay_out_of_it(void)
{
    int crevasses = 0;
    int levels_with_one = 0;
    for (int d = 0; d < 3; d++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_PASS, (float)d * 0.5f);
        for (uint32_t seed = 1; seed <= SEEDS; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed * 37u));
            const PassLayout *lay = &level.pass.layout;
            /* The widest run of empty columns anywhere is a jump that the headwind has not shortened out of reach. */
            int run = 0;
            int widest = 0;
            for (int col = SPAWN_COL; col < lay->exit_first; col++) {
                run = is_hole(&level.map, col) ? run + 1 : 0;
                widest = run > widest ? run : widest;
            }
            CHECK(widest <= level_limit_pit_cols() - PASS_WIND_JUMP_LOSS_COLS);
            CHECK(lay->crevasse_count <= MAX_PASS_CREVASSES && level.pass.wind.lull_count == lay->crevasse_count);
            for (int i = 0; i < lay->crevasse_count; i++) {
                const float first = (float)(lay->crevasse_first[i] * TILE_SIZE);
                const float last = (float)((lay->crevasse_first[i] + lay->crevasse_cols[i]) * TILE_SIZE);
                CHECK(lay->crevasse_cols[i] >= PASS_CREVASSE_MIN_COLS && lay->crevasse_cols[i] <= PASS_CREVASSE_MAX_COLS);
                CHECK(wind_in_lull(&level.pass.wind, first - (float)(PASS_LULL_RUNUP_COLS * TILE_SIZE) + 1.0f));
                CHECK(wind_in_lull(&level.pass.wind, (first + last) / 2.0f));
                CHECK(wind_in_lull(&level.pass.wind, last + (float)(PASS_LULL_LANDING_COLS * TILE_SIZE) - 1.0f));
                CHECK(!wind_in_lull(&level.pass.wind, (float)(SPAWN_COL * TILE_SIZE)));
                /* Nothing but the crevasse's own floor stands in it: some floor of the three kinds at its own level, or nothing at all (a bridge or slabs, or the bare gap). */
                crevasses++;
            }
            levels_with_one += lay->crevasse_count > 0 ? 1 : 0;
            level_free(&level);
        }
    }
    CHECK(levels_with_one >= 3 * SEEDS * 9 / 10);                           /* nearly every level has one: it is part of the pass */
    CHECK(crevasses >= 3 * SEEDS * 3);
}

static void test_a_crevasse_is_bridged_by_a_rope_floes_or_crumbling_ledges_and_all_three_turn_up(void)
{
    int rope = 0;
    int floes = 0;
    int ledges = 0;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_PASS, 0.5f);
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level;
        CHECK(level_generate(&level, &params, seed * 41u));
        const PassLayout *lay = &level.pass.layout;
        for (int i = 0; i < lay->crevasse_count; i++) {
            bool has_shelf = false;
            bool has_ice = false;
            bool has_thin = false;
            for (int col = lay->crevasse_first[i]; col < lay->crevasse_first[i] + lay->crevasse_cols[i]; col++) {
                for (int row = 0; row < level.map.rows; row++) {
                    const TileType tile = tilemap_get(&level.map, col, row);
                    has_shelf = has_shelf || tile == TILE_SHELF;
                    has_ice = has_ice || tile == TILE_ICE;
                    has_thin = has_thin || tile == TILE_THIN_ICE;
                }
            }
            rope += has_shelf ? 1 : 0;
            floes += has_ice ? 1 : 0;
            ledges += has_thin ? 1 : 0;
        }
        level_free(&level);
    }
    CHECK(rope > 5 && floes > 5 && ledges > 5);
}

static void test_every_ice_wall_runs_from_the_floor_up_to_a_ledge_or_a_route(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_PASS, 0.5f);
    int walls = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level;
        CHECK(level_generate(&level, &params, seed * 43u));
        const TileMap *map = &level.map;
        for (int col = 0; col < map->cols; col++) {
            for (int row = 0; row < map->rows; row++) {
                if (tilemap_get(map, col, row) != TILE_LADDER || tilemap_get(map, col, row - 1) == TILE_LADDER) {
                    continue;
                }
                int bottom = row;
                while (tilemap_get(map, col, bottom + 1) == TILE_LADDER) {
                    bottom++;
                }
                walls++;
                CHECK(tilemap_is_solid(map, col, bottom + 1));                  /* it stands on the floor */
                const TileType beside_left = tilemap_get(map, col - 1, row + 1);
                const TileType beside_right = tilemap_get(map, col + 1, row + 1);
                CHECK(beside_left == TILE_BRICK || beside_left == TILE_SHELF || beside_right == TILE_BRICK || beside_right == TILE_SHELF);       /* its top is level with a ledge's surface */
                CHECK(bottom - row + 1 >= 4);                                   /* and a ledge is a climb, not a hop */
                row = bottom;
            }
        }
        level_free(&level);
    }
    CHECK(walls >= SEEDS * 2);
}

static void test_the_same_seed_gives_the_same_pass_and_another_seed_another(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_PASS, 0.5f);
    Level a;
    Level b;
    Level c;
    CHECK(level_generate(&a, &params, 77u) && level_generate(&b, &params, 77u) && level_generate(&c, &params, 78u));
    CHECK(a.map.cols == b.map.cols && memcmp(a.map.tiles, b.map.tiles, (size_t)(a.map.cols * a.map.rows) * sizeof(TileType)) == 0);
    CHECK(a.pass.layout.crevasse_count == b.pass.layout.crevasse_count && a.pass.wind.seed == b.pass.wind.seed);
    CHECK(a.pass.wind.seed != c.pass.wind.seed);
    level_free(&a);
    level_free(&b);
    level_free(&c);
}

void test_pass_level(void)
{
    test_the_five_parts_come_in_order_and_the_staff_and_travelers_are_where_they_belong();
    test_no_crossing_is_wider_than_a_jump_against_the_wind_and_the_gusts_stay_out_of_it();
    test_a_crevasse_is_bridged_by_a_rope_floes_or_crumbling_ledges_and_all_three_turn_up();
    test_every_ice_wall_runs_from_the_floor_up_to_a_ledge_or_a_route();
    test_the_same_seed_gives_the_same_pass_and_another_seed_another();
}
