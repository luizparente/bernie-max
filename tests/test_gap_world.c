/*
 * test_gap_world.c - The hazards' and props' corners (full pools, the ice, no floor, a step in a barrel's way) and the level builders at lengths where a zone does not fit.
 */
#include <string.h>

#include "test.h"

#include "core/config.h"
#include "world/avalanche.h"
#include "world/barrel.h"
#include "world/catapult.h"
#include "world/falls_props.h"
#include "world/geyser.h"
#include "world/halls_props.h"
#include "world/hot_pools.h"
#include "world/level_fort_pockets.h"
#include "world/level_pass.h"
#include "world/levelgen.h"
#include "world/rockfall.h"
#include "world/roller.h"
#include "world/wind.h"
#include "world/wreck_props.h"

#define FLOOR_ROW 12
#define FILLS(add) do { int n_ = 0; while (n_ < 2000 && (add)) { n_++; } CHECK(n_ > 0 && n_ < 2000); } while (0)

static TileMap map;

static void ground(bool floor)
{
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 80, 14));
    for (int col = 0; floor && col < map.cols; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
    }
}

static void test_full_pools_take_no_more(void)
{
    static FallsPropField falls;
    static HallsPropField halls;
    static HotPoolField pools;
    static Wind wind;
    static WreckPropField wreck;
    static BarrelField barrels;
    falls_props_clear(&falls);
    CHECK(falls_props_count(&falls) == 0 && falls_props_count(NULL) == 0);
    CHECK(!falls_props_add(NULL, (FallsPropKind)0, 1.0f, 1.0f) && !falls_props_add(&falls, FPROP_KIND_COUNT, 1.0f, 1.0f));
    FILLS(falls_props_add(&falls, (FallsPropKind)0, 10.0f, 100.0f));
    CHECK(falls_props_count(&falls) == MAX_FALLS_PROPS);
    halls_props_clear(NULL);
    halls_props_clear(&halls);
    CHECK(halls_props_add(NULL, QPROP_MIRROR, 1.0f, 1.0f) == NULL && halls_props_add(&halls, QPROP_KIND_COUNT, 1.0f, 1.0f) == NULL);
    FILLS(halls_props_add(&halls, QPROP_MIRROR, 10.0f, 100.0f) != NULL);
    hot_pools_clear(&pools);
    CHECK(!hot_pools_add(&pools, (Rect){ 10.0f, 10.0f, 0.0f, 4.0f }));
    wind_init(&wind, 1u);
    FILLS(wind_add_lull(&wind, 0.0f, 10.0f));
    static GeyserField geysers;
    memset(&geysers, 0, sizeof geysers);
    FILLS(geysers_add(&geysers, 100.0f, 192.0f, 0.0f));
    geysers.items[0].state = (GeyserState)0;
    CHECK(geysers.items[0].state != GEYSER_ERUPTING && geyser_rect(&geysers.items[0]).h == 0.0f);
    wreck_props_clear(&wreck);
    FILLS(wreck_props_add(&wreck, (WreckPropKind)0, 10.0f, 100.0f, 0));
    barrels_init(&barrels, 1u);
    CHECK(!barrels_add_zone(&barrels, 10, 9));
}

static void test_what_is_in_the_ice_does_not_move(void)
{
    static AvalancheField avalanche;
    static RollerField rollers;
    static CatapultField catapults;
    ground(true);
    avalanche_init(&avalanche, 1u);
    avalanche.items[0] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .frozen = 1.0f };
    avalanche.items[0].pos = (Vec2){ 200.0f, 100.0f };
    avalanche_update(&avalanche, &map, 0.0f, 398.0f, 100.0f);
    CHECK(avalanche.items[0].pos.x == 200.0f);
    rollers_clear(&rollers);
    rollers.items[0] = (Roller){ .active = true, .frozen = 1.0f };
    rollers.items[0].body.pos = (Vec2){ 200.0f, 100.0f };
    rollers_update(&rollers, &map, 0.0f, 398.0f, 1u);
    CHECK(rollers.items[0].body.pos.x == 200.0f);
    catapults_clear(&catapults);
    CHECK(catapults_add(&catapults, 300.0f, (float)(FLOOR_ROW * TILE_SIZE), 1u));
    catapults.items[0].frozen = 1.0f;
    const float waited = catapults.items[0].timer;
    catapults_update(&catapults, &map, (Rect){ 200.0f, 170.0f, 12.0f, 22.0f });
    CHECK(catapults.items[0].timer == waited);
    catapults.items[0].frozen = 0.0f;
    catapults.items[0].state = CATAPULT_FLINGING;
    catapults.items[0].timer = 0.0f;
    CHECK_NEAR(catapult_arm(&catapults.items[0]), 1.0f, 0.001f);
    ground(false);                                         /* over a drop: it still takes aim at him */
    catapults.items[0].state = CATAPULT_IDLE;
    catapults.items[0].timer = 0.0f;
    bool flung = false;
    for (int t = 0; t < 1200 && !flung; t++) {
        catapults_update(&catapults, &map, (Rect){ 200.0f, 170.0f, 12.0f, 22.0f });
        flung = catapults.items[0].ball_flying;
    }
    CHECK(flung);
}

static void test_barrels_hop_a_step_and_give_up_where_there_is_no_floor(void)
{
    static BarrelField barrels;
    const float floor_y = (float)(FLOOR_ROW * TILE_SIZE);
    ground(true);
    barrels_init(&barrels, 1u);
    Barrel *one = &barrels.items[0];
    *one = (Barrel){ .active = true, .state = BARREL_ROLLING };
    one->body.size = (Vec2){ 14.0f, 14.0f };
    one->body.pos = (Vec2){ 20.0f * TILE_SIZE, floor_y - 14.0f };
    one->body.vel.x = -BARREL_SPEED;
    tilemap_set(&map, 19, FLOOR_ROW - 1, TILE_GROUND);
    barrels_update(&barrels, &map, 0.0f, 398.0f, 10.0f);
    CHECK((one->events & BARREL_EVENT_BOUNCE) && one->body.pos.y < floor_y - 14.0f);
    one->frozen = 1.0f;
    const float held = one->body.pos.x;
    barrels_update(&barrels, &map, 0.0f, 398.0f, 10.0f);
    CHECK(one->body.pos.x == held);
    one->frozen = 0.0f;
    barrels_update(&barrels, &map, 1000.0f, 1398.0f, 10.0f);      /* left far behind */
    CHECK(!one->active);
    ground(false);                                                /* nothing to roll in on: it never comes */
    *one = (Barrel){ .active = true, .state = BARREL_WARNING, .timer = BARREL_WARN_TIME };
    barrels_update(&barrels, &map, 0.0f, 398.0f, 10.0f);
    CHECK(!one->active);
    ground(true);
    CHECK(barrels_add_zone(&barrels, 0, 60));
    *one = (Barrel){ .active = true, .state = BARREL_ROLLING };     /* the first place is taken: the next barrel takes another */
    one->body.size = (Vec2){ 14.0f, 14.0f };
    one->body.pos = (Vec2){ 100.0f, floor_y - 14.0f };
    barrels.wait = 0.0f;
    barrels_update(&barrels, &map, 0.0f, 398.0f, 100.0f);
    CHECK(barrels.items[1].active);
    for (int i = 0; i < MAX_BARRELS; i++) {
        barrels.items[i] = *one;
    }
    barrels.wait = 0.0f;
    barrels_update(&barrels, &map, 0.0f, 398.0f, 100.0f);
    CHECK_NEAR(barrels.wait, BARREL_GAP_MIN, 0.001f);
}

static void test_nothing_hangs_from_an_open_sky(void)
{
    static RockfallField rockfall;
    ground(true);
    rockfall_clear(&rockfall, 1u);
    CHECK(rockfall_place_stalactites(&rockfall, &map, 1u, 0, 60) == 0);
}

static void test_the_graveyard_is_a_zone_of_its_own(void)
{
    const PassLayout layout = { .graveyard_first = 40, .graveyard_last = 60 };
    CHECK(pass_zone_at(50, 300, &layout) == PASS_ZONE_GRAVEYARD);
}

/* A level too short (or far too long) for all its zones is still built, with a floor where he starts. */
static void test_every_length_still_builds_a_level(void)
{
    const LevelTheme themes[] = { LEVEL_THEME_PASS, LEVEL_THEME_STABLES, LEVEL_THEME_WRECK, LEVEL_THEME_FORT, LEVEL_THEME_MINE, LEVEL_THEME_CLOCKTOWER };
    const int percent[] = { 25, 40, 55, 70, 250 };
    static Level level;
    for (int t = 0; t < 6; t++) {
        for (int k = 0; k < 5; k++) {
            LevelParams params = level_params_for_theme(themes[t], 0.5f);
            params.length_cols = params.length_cols * percent[k] / 100;
            for (uint32_t seed = 1; seed <= 6; seed++) {
                CHECK(level_generate(&level, &params, seed));
                CHECK(level.spawn.x > 0.0f && level.spawn.x < (float)(level.map.cols * TILE_SIZE));
                if (themes[t] == LEVEL_THEME_FORT) {
                    int cols[FORT_COIN_POCKETS];
                    CHECK(fort_pockets_place(&level, seed, cols) <= FORT_COIN_POCKETS);
                }
                level_free(&level);
            }
        }
    }
}

/* A fort whose floors have something standing over them all along takes no coin pocket. */
static void test_a_cluttered_floor_takes_no_pocket(void)
{
    static Level level;
    LevelParams params = level_params_for_theme(LEVEL_THEME_FORT, 0.5f);
    CHECK(level_generate(&level, &params, 5u));
    for (int col = 0; col < level.map.cols; col++) {
        for (int row = 2; row < level.map.rows; row++) {
            if (tilemap_get(&level.map, col, row) == TILE_GROUND && tilemap_get(&level.map, col, row - 1) == TILE_EMPTY) {
                tilemap_set(&level.map, col, row - 2, TILE_LADDER);
            }
        }
    }
    CHECK(fort_pockets_place(&level, 5u, NULL) == 0);
    level_free(&level);
}

void test_gap_world(void)
{
    test_a_cluttered_floor_takes_no_pocket();
    test_full_pools_take_no_more();
    test_what_is_in_the_ice_does_not_move();
    test_barrels_hop_a_step_and_give_up_where_there_is_no_floor();
    test_nothing_hangs_from_an_open_sky();
    test_the_graveyard_is_a_zone_of_its_own();
    test_every_length_still_builds_a_level();
    tilemap_free(&map);
}
