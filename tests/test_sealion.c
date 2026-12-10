/*
 * test_sealion.c - The sealions of Glimmer Lake (npc/sealion.h, world/game_sealions.h): where they lie, waking and charging, being struck
 * (set back, never gone), the ambush through the ice, falling in the water and coming up again, being frozen, and what they do to him.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "npc/freeze.h"
#include "npc/sealion.h"
#include "world/game.h"
#include "world/game_sealions.h"
#include "world/game_thin_ice.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "test.h"

#define VIEW_W 480
#define ROW_FLOOR (LEVEL_ROWS - 2)

/* A floor of snow bank over ground with a rock of bricks (cols 40..47, two high) and a thin-ice patch at cols 70..73. */
static void rock_map(TileMap *map)
{
    CHECK(tilemap_init(map, 120, LEVEL_ROWS));
    for (int col = 0; col < map->cols; col++) {
        const bool thin = col >= 70 && col <= 73;
        tilemap_set(map, col, ROW_FLOOR, thin ? TILE_THIN_ICE : TILE_GROUND);
        tilemap_set(map, col, LEVEL_ROWS - 1, thin ? TILE_THIN_ICE : TILE_GROUND);
    }
    for (int col = 40; col <= 47; col++) {
        tilemap_set(map, col, ROW_FLOOR - 1, TILE_BRICK);
        tilemap_set(map, col, ROW_FLOOR - 2, TILE_BRICK);
    }
}

static float centre_of(const Sealion *s)
{
    return s->body.pos.x + s->body.size.x / 2.0f;
}

static const Vec2 NOBODY = { -9999.0f, (float)(ROW_FLOOR * TILE_SIZE) };

static void run(SealionField *sealions, const TileMap *map, Vec2 target, int ticks)
{
    const Rect box = { target.x - 6.0f, target.y - 22.0f, 12.0f, 22.0f };
    for (int i = 0; i < ticks; i++) {
        sealions_update(sealions, map, target, box, (float)VIEW_W);
    }
}

static void test_sealions_are_placed_on_the_big_rocks_and_under_wide_thin_ice(void)
{
    TileMap map;
    rock_map(&map);
    SealionField a;
    SealionField b;
    int sleepers = 0;
    int ambushers = 0;
    for (uint32_t seed = 1; seed <= 100; seed++) {
        sealions_place(&a, &map, seed, 0, 119);
        for (int i = 0; i < MAX_SEALIONS; i++) {
            const Sealion *s = &a.items[i];
            if (!s->active) {
                continue;
            }
            if (s->phase == SEALION_ASLEEP) {
                sleepers++;
                CHECK(s->body.pos.x >= 40.0f * 16.0f && s->body.pos.x + s->body.size.x <= 48.0f * 16.0f);
                CHECK_NEAR(s->body.pos.y + s->body.size.y, (float)((ROW_FLOOR - 2) * TILE_SIZE), 0.01f);   /* on top of the rock */
            } else {
                ambushers++;
                CHECK(s->phase == SEALION_LURKING && s->patch_col == 70 && s->patch_cols == 4);
                CHECK(!sealion_visible(s));
            }
        }
    }
    CHECK(sleepers > SEALION_ROCK_PERCENT / 2 && sleepers < SEALION_ROCK_PERCENT * 2 &&
          ambushers > SEALION_AMBUSH_PERCENT * 2 / 3 && ambushers < SEALION_AMBUSH_PERCENT * 4 / 3);     /* the chances, of 100 seeds */
    CHECK(sealions_place(&a, &map, 9u, 0, 119) == sealions_place(&b, &map, 9u, 0, 119));
    CHECK(sealions_place(&a, &map, 9u, 50, 119) <= 1);                                    /* the rock is before the first column */
    tilemap_free(&map);
}

static void test_a_thin_patch_of_two_columns_has_no_room_for_one_and_the_field_can_fill(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 40, LEVEL_ROWS));
    for (int col = 0; col < 40; col++) {
        const bool thin = col == 10 || col == 11;
        tilemap_set(&map, col, ROW_FLOOR, thin ? TILE_THIN_ICE : TILE_GROUND);
        tilemap_set(&map, col, LEVEL_ROWS - 1, thin ? TILE_THIN_ICE : TILE_GROUND);
    }
    SealionField sealions;
    for (uint32_t seed = 1; seed <= 20; seed++) {
        CHECK(sealions_place(&sealions, &map, seed, 0, 39) == 0);
    }
    /* A pit in the run of rock: a column with no floor ends it (there is nothing to sleep on). */
    for (int col = 20; col < 28; col++) {
        tilemap_set(&map, col, ROW_FLOOR - 1, TILE_BRICK);
    }
    for (int row = 0; row < LEVEL_ROWS; row++) {
        tilemap_set(&map, 23, row, TILE_EMPTY);
    }
    for (uint32_t seed = 1; seed <= 20; seed++) {
        CHECK(sealions_place(&sealions, &map, seed, 0, 39) == 0);
    }
    sealions_clear(&sealions);
    for (int i = 0; i < MAX_SEALIONS; i++) {
        CHECK(sealions_add_sleeper(&sealions, (Vec2){ 100.0f + (float)i, 100.0f }, 1u) == i);
    }
    CHECK(sealions_add_sleeper(&sealions, (Vec2){ 5.0f, 100.0f }, 1u) == -1);
    CHECK(sealions_add_ambusher(&sealions, 10, 3, 1u) == -1 && sealions_count(&sealions) == MAX_SEALIONS);
    tilemap_free(&map);
}

static Sealion *sleeper_on_rock(SealionField *sealions)
{
    sealions_clear(sealions);
    CHECK(sealions_add_sleeper(sealions, (Vec2){ 44.0f * 16.0f, (float)((ROW_FLOOR - 2) * TILE_SIZE) }, 3u) == 0);
    return &sealions->items[0];
}

static void test_it_sleeps_breathing_and_does_not_wake_for_a_far_away_bernie(void)
{
    TileMap map;
    rock_map(&map);
    SealionField sealions;
    Sealion *s = sleeper_on_rock(&sealions);
    int snores = 0;
    for (int i = 0; i < 12 * TICKS_PER_SECOND; i++) {
        run(&sealions, &map, NOBODY, 1);
        snores += s->events & SEALION_EVENT_SNORE ? 1 : 0;
        CHECK(s->phase == SEALION_ASLEEP);
    }
    CHECK(snores >= 3 && snores <= 5);
    const SealionPose pose = sealion_pose(s);
    CHECK(pose.rise == 0.0f && pose.breathe >= 0.0f && pose.breathe <= 1.0f);
    CHECK(sealions_touching(&sealions, sealion_rect(s)) < 0);          /* asleep, it hurts nothing */
    tilemap_free(&map);
}

/* Makes the sleeper wake whenever he comes near: its traits are forced. */
static void wake_when_near(Sealion *s)
{
    s->waker.awakens = true;
    s->waker.range = 1.0f;
}

static void test_it_wakes_roars_and_charges_and_a_charge_hurts(void)
{
    TileMap map;
    rock_map(&map);
    SealionField sealions;
    Sealion *s = sleeper_on_rock(&sealions);
    wake_when_near(s);
    const Vec2 him = { 44.0f * 16.0f + 120.0f, (float)(ROW_FLOOR * TILE_SIZE) };
    int roars = 0;
    bool woke = false;
    for (int i = 0; i < 2 * TICKS_PER_SECOND && s->phase != SEALION_CHARGING; i++) {
        run(&sealions, &map, him, 1);
        roars += s->events & SEALION_EVENT_ROAR ? 1 : 0;
        woke = woke || s->phase == SEALION_WAKING;
        if (s->phase == SEALION_WAKING) {
            CHECK(s->facing == 1);                                         /* it looks at him */
            CHECK(sealions_touching(&sealions, (Rect){ s->body.pos.x, s->body.pos.y, 12.0f, 22.0f }) < 0);   /* the wake is harmless */
        }
    }
    CHECK(woke && roars == 1 && s->phase == SEALION_CHARGING);
    CHECK(s->time < 0.1f && sealion_pose(s).rise > 0.5f);
    float speed_max = 0.0f;
    int steps = 0;
    bool hurt = false;
    for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
        run(&sealions, &map, him, 1);
        speed_max = maxf(speed_max, fabsf(s->body.vel.x));
        steps += s->events & SEALION_EVENT_STEP ? 1 : 0;
        hurt = hurt || sealions_touching(&sealions, (Rect){ him.x - 6.0f, him.y - 22.0f, 12.0f, 22.0f }) == 0;
    }
    CHECK(speed_max > 70.0f && speed_max <= SEALION_CHARGE_SPEED + 0.5f && steps >= 3 && hurt);
    CHECK(fabsf(centre_of(s) - him.x) < SEALION_STAND_OFF + 4.0f);         /* it stops close and glares */
    tilemap_free(&map);
}

static void test_a_blow_sets_it_back_and_it_comes_again_it_is_never_gone(void)
{
    TileMap map;
    rock_map(&map);
    SealionField sealions;
    Sealion *s = sleeper_on_rock(&sealions);
    wake_when_near(s);
    const Vec2 him = { 44.0f * 16.0f + 140.0f, (float)(ROW_FLOOR * TILE_SIZE) };
    run(&sealions, &map, him, 3 * TICKS_PER_SECOND);
    CHECK(s->phase == SEALION_CHARGING);
    CHECK(sealions_strike(&sealions, (Rect){ 0.0f, 0.0f, 5.0f, 5.0f }, 1) == 0);
    const float before = centre_of(s);
    CHECK(sealions_strike(&sealions, sealion_rect(s), -1) == 1 && s->phase == SEALION_STUNNED && (s->events & SEALION_EVENT_STRUCK));
    CHECK(s->facing == 1 && s->body.vel.x < 0.0f);                      /* knocked back from the side he hit it on, facing him */
    CHECK(sealions_strike(&sealions, sealion_rect(s), -1) == 0);        /* nothing more while it is reeling */
    CHECK(sealions_touching(&sealions, sealion_rect(s)) < 0);           /* and it hurts nothing */
    int ticks = 0;
    float least = before;
    while (s->phase == SEALION_STUNNED && ticks < 4 * TICKS_PER_SECOND) {
        run(&sealions, &map, him, 1);
        least = minf(least, centre_of(s));
        ticks++;
        CHECK(sealion_pose(s).shake >= -1.0f && sealion_pose(s).shake <= 1.0f);
    }
    CHECK(least < before - 8.0f);                                        /* it was thrown back */
    CHECK((float)ticks / (float)TICKS_PER_SECOND > SEALION_STUN_TIME - 0.1f && (float)ticks / (float)TICKS_PER_SECOND < SEALION_STUN_TIME + 0.1f);
    CHECK(s->phase == SEALION_CHARGING && s->active);                    /* back on him: it never goes away */
    /* Again, and again: always back. */
    for (int round = 0; round < 3; round++) {
        CHECK(sealions_strike(&sealions, sealion_rect(s), 1) == 1);
        run(&sealions, &map, him, 3 * TICKS_PER_SECOND);
        CHECK(s->active && s->phase == SEALION_CHARGING);
    }
    /* A sleeper hit in its sleep wakes reeling; one that is waking can be hit too. */
    s = sleeper_on_rock(&sealions);
    CHECK(sealions_strike(&sealions, sealion_rect(s), 1) == 1 && s->phase == SEALION_STUNNED);
    s = sleeper_on_rock(&sealions);
    s->phase = SEALION_WAKING;
    CHECK(sealions_strike(&sealions, sealion_rect(s), 1) == 1);
    tilemap_free(&map);
}

static void test_out_of_sight_a_charger_stands_and_glares_it_does_not_leave(void)
{
    TileMap map;
    rock_map(&map);
    SealionField sealions;
    Sealion *s = sleeper_on_rock(&sealions);
    s->phase = SEALION_CHARGING;
    run(&sealions, &map, (Vec2){ 44.0f * 16.0f + 120.0f, (float)(ROW_FLOOR * TILE_SIZE) }, 30);
    CHECK(s->body.vel.x != 0.0f);
    const float at = centre_of(s);
    run(&sealions, &map, NOBODY, 2 * TICKS_PER_SECOND);
    CHECK(s->active && s->phase == SEALION_CHARGING && fabsf(centre_of(s) - at) < 30.0f);
    run(&sealions, &map, (Vec2){ centre_of(s), (float)((ROW_FLOOR - 6) * TILE_SIZE) }, 10);          /* far above it: not in sight either */
    CHECK(fabsf(s->body.vel.x) < 1.0f);
    tilemap_free(&map);
}

static Sealion *ambusher(SealionField *sealions)
{
    sealions_clear(sealions);
    CHECK(sealions_add_ambusher(sealions, 70, 4, 5u) == 0);
    return &sealions->items[0];
}

static void test_under_the_ice_it_waits_until_he_is_over_it_then_warns_and_bursts_up_at_him(void)
{
    TileMap map;
    rock_map(&map);
    SealionField sealions;
    Sealion *s = ambusher(&sealions);
    CHECK(s->home.x == 72.0f * 16.0f && s->home.y == (float)(ROW_FLOOR * TILE_SIZE) && !sealion_visible(s));
    run(&sealions, &map, (Vec2){ 40.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) }, 3 * TICKS_PER_SECOND);
    CHECK(s->phase == SEALION_LURKING);                                  /* far: it waits */
    run(&sealions, &map, (Vec2){ 70.0f * 16.0f, (float)((ROW_FLOOR - 5) * TILE_SIZE) }, 5);
    CHECK(s->phase == SEALION_LURKING);                                  /* up in the air over it: not yet */
    const Vec2 him = { 71.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) };
    run(&sealions, &map, him, 1);
    CHECK(s->phase == SEALION_WARNING && (s->events & SEALION_EVENT_WARN) && s->facing != 0);
    CHECK(sealions_touching(&sealions, (Rect){ s->home.x - 6.0f, s->home.y - 22.0f, 12.0f, 22.0f }) < 0);   /* nothing to touch yet */
    CHECK(sealions_freeze(&sealions, (Rect){ s->home.x - 30.0f, s->home.y - 30.0f, 60.0f, 60.0f }) == 0);   /* nor to freeze */
    CHECK(sealions_strike(&sealions, (Rect){ s->home.x - 30.0f, s->home.y - 30.0f, 60.0f, 60.0f }, 1) == 0);
    int burst_tick = -1;
    for (int tick = 1; tick < 2 * TICKS_PER_SECOND && burst_tick < 0; tick++) {
        run(&sealions, &map, him, 1);
        if (s->events & SEALION_EVENT_BURST) {
            burst_tick = tick;
        }
    }
    CHECK((float)burst_tick / (float)TICKS_PER_SECOND > SEALION_WARN_TIME - 0.1f && (float)burst_tick / (float)TICKS_PER_SECOND < SEALION_WARN_TIME + 0.1f);
    CHECK(s->phase == SEALION_BREACH && s->body.vel.y < -200.0f && sealion_visible(s));
    CHECK(sealion_pose(s).jaw == 1.0f && sealion_pose(s).tilt < 0.0f);   /* up, jaws wide */
    /* The rule breaks the ice at that moment (see the game test); here the hole is opened by hand, and it comes down and charges. */
    for (int col = 70; col <= 73; col++) {
        tilemap_set(&map, col, ROW_FLOOR, TILE_EMPTY);
        tilemap_set(&map, col, LEVEL_ROWS - 1, TILE_EMPTY);
    }
    bool landed = false;
    float highest = s->body.pos.y;
    for (int i = 0; i < 3 * TICKS_PER_SECOND && !landed; i++) {
        run(&sealions, &map, him, 1);
        highest = minf(highest, s->body.pos.y);
        landed = (s->events & SEALION_EVENT_LAND) != 0;
        if (s->phase == SEALION_LURKING) {
            break;
        }
    }
    CHECK(highest < (float)(ROW_FLOOR * TILE_SIZE) - 20.0f);             /* it came right up out of the water */
    tilemap_free(&map);
}

static void test_a_breach_that_comes_down_on_the_bank_charges_one_that_comes_down_in_the_hole_swims_and_comes_again(void)
{
    TileMap map;
    rock_map(&map);
    SealionField sealions;
    Sealion *s = ambusher(&sealions);
    /* On the bank beside the patch: it lands and charges. */
    s->phase = SEALION_BREACH;
    s->body.pos = (Vec2){ 66.0f * 16.0f, (float)((ROW_FLOOR - 2) * TILE_SIZE) };
    s->body.vel = (Vec2){ 0.0f, 0.0f };
    run(&sealions, &map, (Vec2){ 60.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) }, 60);
    CHECK(s->phase == SEALION_CHARGING);
    /* Over the hole: it drops in, splashes, lurks, and after SEALION_RETURN_TIME breaks the surface again, with no ice left to break. */
    for (int col = 70; col <= 73; col++) {
        tilemap_set(&map, col, ROW_FLOOR, TILE_EMPTY);
        tilemap_set(&map, col, LEVEL_ROWS - 1, TILE_EMPTY);
    }
    s->phase = SEALION_CHARGING;
    s->body.pos = (Vec2){ 70.5f * 16.0f, (float)((ROW_FLOOR - 2) * TILE_SIZE) };
    s->body.vel = (Vec2){ 0.0f, 0.0f };
    const Vec2 him = { 75.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) };
    bool splashed = false;
    for (int i = 0; i < 2 * TICKS_PER_SECOND && s->phase != SEALION_LURKING; i++) {
        run(&sealions, &map, him, 1);
        splashed = splashed || (s->events & SEALION_EVENT_SPLASH) != 0;
    }
    CHECK(splashed && s->phase == SEALION_LURKING && s->patch_col == -1 && !sealion_visible(s));
    run(&sealions, &map, him, (int)(SEALION_RETURN_TIME * (float)TICKS_PER_SECOND) - 10);
    CHECK(s->phase == SEALION_LURKING);
    run(&sealions, &map, him, 20);
    CHECK(s->phase == SEALION_WARNING);
    run(&sealions, &map, him, (int)(SEALION_WARN_TIME * (float)TICKS_PER_SECOND) + 2);
    CHECK(s->phase == SEALION_BREACH || s->phase == SEALION_CHARGING);
    /* One that is still thrown out of the water when it is already below the bottom of the world drops back in. */
    s->phase = SEALION_BREACH;
    s->body.pos = (Vec2){ 71.0f * 16.0f, (float)(LEVEL_ROWS * TILE_SIZE) + 20.0f };
    s->body.vel = (Vec2){ 0.0f, 10.0f };
    run(&sealions, &map, him, 1);
    CHECK(s->phase == SEALION_LURKING);
    /* A swimmer that cannot see him keeps lurking. */
    sealions_clear(&sealions);
    CHECK(sealions_add_ambusher(&sealions, 70, 4, 5u) == 0);
    s = &sealions.items[0];
    s->patch_col = -1;
    run(&sealions, &map, NOBODY, 5 * TICKS_PER_SECOND);
    CHECK(s->phase == SEALION_LURKING);
    tilemap_free(&map);
}

static void test_the_ice_freezes_it_for_five_seconds_in_the_air_too(void)
{
    TileMap map;
    rock_map(&map);
    SealionField sealions;
    Sealion *s = sleeper_on_rock(&sealions);
    s->phase = SEALION_CHARGING;
    run(&sealions, &map, (Vec2){ 44.0f * 16.0f + 100.0f, (float)(ROW_FLOOR * TILE_SIZE) }, 20);
    CHECK(sealions_freeze(&sealions, sealion_rect(s)) == 1 && (s->events & SEALION_EVENT_FROZEN) && sealions_freeze(&sealions, sealion_rect(s)) == 0);
    const float held = centre_of(s);
    CHECK(sealions_strike(&sealions, sealion_rect(s), 1) == 0 && sealions_touching(&sealions, sealion_rect(s)) < 0);   /* a block of ice: no blow, no bite */
    run(&sealions, &map, (Vec2){ held + 80.0f, (float)(ROW_FLOOR * TILE_SIZE) }, (int)(FREEZE_SECONDS * (float)TICKS_PER_SECOND) - 4);
    CHECK(centre_of(s) == held && sealion_pose(s).frozen > 0.0f);
    bool thawed = false;
    for (int i = 0; i < 10 && !thawed; i++) {
        run(&sealions, &map, (Vec2){ held + 80.0f, (float)(ROW_FLOOR * TILE_SIZE) }, 1);
        thawed = (s->events & SEALION_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    run(&sealions, &map, (Vec2){ held + 80.0f, (float)(ROW_FLOOR * TILE_SIZE) }, 30);
    CHECK(centre_of(s) != held);
    /* Frozen in mid-air it still comes down. */
    s->body.pos.y -= 60.0f;
    s->body.vel.y = 0.0f;
    CHECK(sealions_freeze(&sealions, sealion_rect(s)) == 1);
    const float up = s->body.pos.y;
    run(&sealions, &map, NOBODY, 5);
    CHECK(s->body.pos.y > up);
    tilemap_free(&map);
}

static void test_poses_stay_in_range_in_every_phase(void)
{
    Sealion s = { .active = true, .body = { { 0.0f, 0.0f }, { SEALION_WIDTH, SEALION_HEIGHT }, { 20.0f, -300.0f } }, .facing = 1 };
    const SealionPhase phases[] = { SEALION_ASLEEP, SEALION_WAKING, SEALION_CHARGING, SEALION_STUNNED, SEALION_LURKING, SEALION_WARNING, SEALION_BREACH };
    for (size_t i = 0; i < sizeof phases / sizeof phases[0]; i++) {
        s.phase = phases[i];
        for (float t = 0.0f; t < 1.5f; t += 0.13f) {
            s.time = t;
            s.clock = t * 3.0f;
            s.walk_distance = t * 40.0f;
            const SealionPose p = sealion_pose(&s);
            CHECK(p.rise >= 0.0f && p.rise <= 1.0f && p.head_lift >= 0.0f && p.head_lift <= 1.0f && p.jaw >= 0.0f && p.jaw <= 1.0f);
            CHECK(p.waddle >= -1.0f && p.waddle <= 1.0f && p.breathe >= 0.0f && p.breathe <= 1.0f && fabsf(p.tilt) <= 40.0f);
        }
    }
    s.phase = SEALION_WAKING;
    s.time = SEALION_WAKE_TIME * 0.7f;
    CHECK(sealion_pose(&s).jaw == 1.0f);                                  /* the roar */
    s.time = SEALION_WAKE_TIME * 0.2f;
    CHECK(sealion_pose(&s).jaw == 0.0f);
}

/* ---- In the game ---------------------------------------------------------------------------------------- */

static void lake_game(Game *game)
{
    TileMap map;
    rock_map(&map);
    game_init_blank(game, VIEW_W, &map, (Vec2){ 30.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) });
    game->params.theme = LEVEL_THEME_LAKE;
    (void)thin_ice_scan(&game->thin_ice, &game->map);
    sealions_clear(&game->sealions);
}

static void play(Game *game, uint32_t buttons, int ticks)
{
    Input input = { 0 };
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

static void test_an_ambush_breaks_the_ice_under_him_and_he_goes_into_the_water(void)
{
    Game game;
    lake_game(&game);
    CHECK(sealions_add_ambusher(&game.sealions, 70, 4, 5u) == 0);
    game.player.body.pos = (Vec2){ 71.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) - 22.0f };
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    play(&game, 0u, 10);
    CHECK(game.sealions.items[0].phase == SEALION_WARNING && !game.thin_ice.items[0].broken && game.deaths == 0);
    bool shattered = false;
    for (int i = 0; i < 2 * TICKS_PER_SECOND && !shattered; i++) {
        play(&game, 0u, 1);
        shattered = (game.thin_ice.items[0].events & THIN_ICE_EVENT_SHATTER) != 0;
    }
    CHECK(shattered && game.thin_ice.items[0].broken && tilemap_get(&game.map, 71, ROW_FLOOR) == TILE_EMPTY);
    CHECK(game.player.body.pos.x > 66.0f * 16.0f - 40.0f);               /* (it burst at him: the breach shoves him) */
    game.player.body.pos = (Vec2){ 71.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) - 22.0f };    /* ...so put him over the hole to see what the hole does */
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    play(&game, 0u, 3 * TICKS_PER_SECOND);
    CHECK(game.water_falls == 1 && game.deaths == 1);                      /* whatever is on it falls */
    game_free(&game);
}

static void test_a_charging_sealion_shoves_him_and_his_fist_sets_it_back(void)
{
    Game game;
    lake_game(&game);
    CHECK(sealions_add_sleeper(&game.sealions, (Vec2){ 34.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) }, 5u) == 0);
    Sealion *s = &game.sealions.items[0];
    s->phase = SEALION_CHARGING;
    s->facing = -1;
    play(&game, 0u, 150);
    CHECK(game.player.stagger_timer > 0.0f || game.player.body.pos.x < 30.0f * 16.0f - 4.0f || s->body.vel.x == 0.0f);
    CHECK(s->active);
    /* His fist. */
    const Rect body = body_rect(&game.player.body);
    s->body.pos = (Vec2){ body.x + body.w + 2.0f, body.y + body.h - SEALION_HEIGHT };
    s->body.vel = (Vec2){ 0.0f, 0.0f };
    s->phase = SEALION_CHARGING;
    game.player.facing = FACING_RIGHT;
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game_update_sealions(&game);
    CHECK(s->phase == SEALION_STUNNED);
    /* A somersault, a boomerang, a fireball. */
    s->phase = SEALION_CHARGING;
    s->body.pos = (Vec2){ body.x + body.w - 2.0f, body.y + body.h - SEALION_HEIGHT };
    s->body.vel = (Vec2){ 0.0f, 0.0f };
    game.player.punch_timer = 0.0f;
    game.player.somersaulting = true;
    game.player.body.vel.x = 40.0f;
    game_update_sealions(&game);
    CHECK(s->phase == SEALION_STUNNED);
    game.player.somersaulting = false;
    s->phase = SEALION_CHARGING;
    s->body.vel = (Vec2){ 0.0f, 0.0f };
    game.player.has_boomerang = true;
    game.player.boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { s->body.pos.x + 10.0f, s->body.pos.y + 10.0f } };
    game_update_sealions(&game);
    CHECK(s->phase == SEALION_STUNNED);
    game.player.boomerang.flying = false;
    s->phase = SEALION_CHARGING;
    CHECK(fireball_launch(&game.fireball, (Vec2){ s->body.pos.x + 8.0f, s->body.pos.y + 10.0f }, 1));
    game_update_sealions(&game);
    CHECK(s->phase == SEALION_STUNNED);
    game_free(&game);
}

static void test_a_sealion_standing_on_thin_ice_starts_it_and_the_lake_level_has_them(void)
{
    Game game;
    lake_game(&game);
    CHECK(sealions_add_sleeper(&game.sealions, (Vec2){ 72.0f * 16.0f, (float)(ROW_FLOOR * TILE_SIZE) }, 5u) == 0);
    game.sealions.items[0].phase = SEALION_STUNNED;
    play(&game, 0u, 5);
    CHECK(game.thin_ice.items[0].clock >= 0.0f);
    game_free(&game);
    int levels_with = 0;
    for (uint32_t seed = 1; seed <= 12; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, 0.5f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 71u));
        levels_with += sealions_count(&level.sealions) > 0 ? 1 : 0;
        level_free(&level);
    }
    CHECK(levels_with >= 10);
}

void test_sealion(void)
{
    test_sealions_are_placed_on_the_big_rocks_and_under_wide_thin_ice();
    test_a_thin_patch_of_two_columns_has_no_room_for_one_and_the_field_can_fill();
    test_it_sleeps_breathing_and_does_not_wake_for_a_far_away_bernie();
    test_it_wakes_roars_and_charges_and_a_charge_hurts();
    test_a_blow_sets_it_back_and_it_comes_again_it_is_never_gone();
    test_out_of_sight_a_charger_stands_and_glares_it_does_not_leave();
    test_under_the_ice_it_waits_until_he_is_over_it_then_warns_and_bursts_up_at_him();
    test_a_breach_that_comes_down_on_the_bank_charges_one_that_comes_down_in_the_hole_swims_and_comes_again();
    test_the_ice_freezes_it_for_five_seconds_in_the_air_too();
    test_poses_stay_in_range_in_every_phase();
    test_an_ambush_breaks_the_ice_under_him_and_he_goes_into_the_water();
    test_a_charging_sealion_shoves_him_and_his_fist_sets_it_back();
    test_a_sealion_standing_on_thin_ice_starts_it_and_the_lake_level_has_them();
}
