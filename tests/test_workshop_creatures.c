/*
 * test_workshop_creatures.c - The Elf Workshop's creatures (npc/trundler.h, jumper.h, chugger.h), the Clockwork Yo-Yo (items/yoyo.h) and the rules between them and the world
 * (world/game_trundlers.h ... game_workshop.h, game_yoyo.h, game_boiler.h).
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/yoyo.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/chugger.h"
#include "npc/crusher.h"
#include "npc/freeze.h"
#include "npc/grunt.h"
#include "npc/gull.h"
#include "npc/jumper.h"
#include "npc/penguin.h"
#include "npc/sealion.h"
#include "npc/sniper.h"
#include "npc/trundler.h"
#include "npc/villager.h"
#include "world/game.h"
#include "world/game_belts.h"
#include "world/game_bats.h"
#include "world/game_boiler.h"
#include "world/game_burrowers.h"
#include "world/game_chuggers.h"
#include "world/game_crushers.h"
#include "world/game_grunts.h"
#include "world/game_gulls.h"
#include "world/game_jumpers.h"
#include "world/game_machines.h"
#include "world/game_movers.h"
#include "world/game_rollers.h"
#include "world/game_sealions.h"
#include "world/game_snipers.h"
#include "world/game_trundlers.h"
#include "world/game_valves.h"
#include "world/game_villagers.h"
#include "player/player_boomerang.h"
#include "world/game_stage_clear.h"
#include "world/game_workshop.h"
#include "world/game_yoyo.h"
#include "world/levelgen.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_Y (12.0f * (float)TILE_SIZE)

static const Rect k_nowhere = { -500.0f, -500.0f, 4.0f, 4.0f };

/* ---- helpers ---- */

static void flat_map(TileMap *map)
{
    CHECK(tilemap_init(map, 120, 14));
    for (int col = 0; col < 120; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

/* A workshop game with a plain street for the first hundred columns and nothing living in it. */
static void workshop_game(Game *game)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    Workshop *w = &game->workshop;
    belts_clear(&w->belts);
    movers_clear(&w->movers);
    steams_clear(&w->steams);
    presses_clear(&w->presses);
    valves_clear(&w->valves);
    rollers_clear(&w->rollers);
    trundlers_clear(&w->trundlers);
    jumpers_clear(&w->jumpers);
    chuggers_clear(&w->chuggers);
    penguins_clear(&game->penguins);
    for (int col = 0; col < 100; col++) {
        for (int row = 0; row < 12; row++) {
            tilemap_set(&game->map, col, row, TILE_EMPTY);
        }
        tilemap_set(&game->map, col, 12, TILE_GROUND);
        tilemap_set(&game->map, col, 13, TILE_GROUND);
    }
}

static void run_for(Game *game, uint32_t buttons, int ticks)
{
    Input input = { 0 };
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

/* He holds the Yo-Yo and it is out, striking, with its middle at `at`. */
static void yoyo_out_at(Game *game, Vec2 at, int dir)
{
    game->player.has_lantern = true;
    game->player.lantern_is_yoyo = true;
    game->yoyo = (Yoyo){ .state = YOYO_OUT, .pos = at, .hand = at, .dir = dir };
}

static Vec2 centre(Rect r)
{
    return (Vec2){ r.x + r.w / 2.0f, r.y + r.h / 2.0f };
}

static Rect middle(Rect r)
{
    return (Rect){ r.x + r.w / 2.0f - 1.0f, r.y + r.h / 2.0f - 1.0f, 2.0f, 2.0f };
}

/* ---- trundlers ---- */

static void test_a_trundler_marches_about_its_home_and_turns_at_a_ledge_and_a_wall(void)
{
    TileMap map;
    flat_map(&map);
    for (int col = 30; col < 120; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);                                       /* the floor ends at column 29 */
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    TrundlerField field;
    trundlers_clear(&field);
    CHECK(trundlers_count(&field) == 0);
    CHECK(trundlers_add(&field, (Vec2){ 27.0f * TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 3u));
    const Trundler *t = &field.items[0];
    CHECK(t->active && t->state == TRUNDLER_WALKING && t->coat >= 0 && t->coat < TRUNDLER_COATS);
    float far_right = 0.0f;
    int steps = 0;
    for (int i = 0; i < 600; i++) {
        trundlers_update(&field, &map);
        far_right = fmaxf(far_right, t->body.pos.x + t->body.size.x);
        steps += (t->events & TRUNDLER_EVENT_STEP) ? 1 : 0;
        CHECK(t->body.pos.y + t->body.size.y <= FLOOR_Y + 0.5f);                     /* never walks off the edge */
    }
    CHECK(far_right <= 30.0f * TILE_SIZE + 3.0f);
    CHECK(steps > 20);
    tilemap_set(&map, 26, 11, TILE_BRICK);                                            /* a wall: it turns round */
    tilemap_set(&map, 26, 10, TILE_BRICK);
    field.items[0].body.pos.x = 24.0f * TILE_SIZE;
    field.items[0].home_x = 24.0f * TILE_SIZE;
    field.items[0].facing = 1;
    for (int i = 0; i < 120; i++) {
        trundlers_update(&field, &map);
    }
    CHECK(t->body.pos.x + t->body.size.x <= 26.0f * TILE_SIZE + 0.5f);
    tilemap_free(&map);
}

static void test_a_trundler_turns_round_when_it_is_far_from_its_home(void)
{
    TileMap map;
    flat_map(&map);
    TrundlerField field;
    trundlers_clear(&field);
    CHECK(trundlers_add(&field, (Vec2){ 50.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 8u));
    float least = 1e9f;
    float most = 0.0f;
    for (int i = 0; i < 1200; i++) {
        trundlers_update(&field, &map);
        least = fminf(least, field.items[0].body.pos.x);
        most = fmaxf(most, field.items[0].body.pos.x);
    }
    CHECK(least > 50.0f * TILE_SIZE - TRUNDLER_PATROL_RADIUS_PX - 14.0f && most < 50.0f * TILE_SIZE + TRUNDLER_PATROL_RADIUS_PX + 14.0f);
    CHECK(most - least > TRUNDLER_PATROL_RADIUS_PX);
    tilemap_free(&map);
}

static void test_blows_fling_a_soldier_and_a_stomp_topples_it_and_both_end_it(void)
{
    TileMap map;
    flat_map(&map);
    TrundlerField field;
    trundlers_clear(&field);
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        CHECK(trundlers_add(&field, (Vec2){ 5.0f + (float)i * 3.0f, FLOOR_Y }, FACING_RIGHT, (uint32_t)i));
    }
    CHECK(!trundlers_add(&field, (Vec2){ 0.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    trundlers_clear(&field);
    CHECK(trundlers_add(&field, (Vec2){ 200.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    CHECK(trundlers_add(&field, (Vec2){ 400.0f, FLOOR_Y }, FACING_RIGHT, 2u));
    const Rect first = trundler_rect(&field.items[0]);
    CHECK(trundlers_touching(&field, first) == 0 && trundlers_touching(&field, k_nowhere) == -1);
    CHECK(trundlers_strike(&field, k_nowhere, 1) == 0);
    CHECK(trundlers_strike(&field, first, -1) == 1);
    const Trundler *flung = &field.items[0];
    CHECK(flung->state == TRUNDLER_FLUNG && flung->facing == -1 && flung->body.vel.x < 0.0f && flung->body.vel.y < 0.0f);
    CHECK((flung->events & TRUNDLER_EVENT_STRUCK) != 0);
    CHECK(trundlers_touching(&field, first) == -1 && trundlers_strike(&field, first, 1) == 0);      /* a flung soldier is not struck twice */
    const float y0 = flung->body.pos.y;
    trundlers_update(&field, &map);
    CHECK(flung->body.pos.x < 200.0f - 6.0f && flung->body.pos.y != y0);
    for (int i = 0; i < 400 && flung->active; i++) {
        trundlers_update(&field, &map);
    }
    CHECK(!flung->active && trundlers_count(&field) == 1);                            /* gone for good (once it had flown out of sight: test_fling.c) */

    const Rect second = trundler_rect(&field.items[1]);
    CHECK(trundlers_stomp(&field, k_nowhere) == 0);
    CHECK(trundlers_stomp(&field, second) == 1);
    const Trundler *toppled = &field.items[1];
    CHECK(toppled->state == TRUNDLER_FLUNG && (toppled->events & TRUNDLER_EVENT_STOMPED));
    CHECK(toppled->body.vel.y < 0.0f && toppled->body.vel.x != 0.0f);                 /* thrown at that instant: nothing waits before the throw, as with a struck penguin */
    CHECK(trundlers_touching(&field, second) == -1 && trundlers_stomp(&field, second) == 0);
    const float y_before = toppled->body.pos.y;
    trundlers_update(&field, &map);
    CHECK(toppled->body.pos.y < y_before - 2.0f);                              /* already in the air */
    CHECK(toppled->active && trundler_pose(toppled).lean == 1.0f);                    /* thrown back, arms out, as it flies off */
    for (int i = 0; i < 400 && toppled->active; i++) {
        trundlers_update(&field, &map);
    }
    CHECK(trundlers_count(&field) == 0);
    CHECK(trundlers_strike(&field, k_nowhere, 1) == 0);
    tilemap_free(&map);
}

static void test_a_frozen_soldier_stands_still_harmless_until_it_thaws_and_a_blow_breaks_the_ice(void)
{
    TileMap map;
    flat_map(&map);
    TrundlerField field;
    trundlers_clear(&field);
    CHECK(trundlers_add(&field, (Vec2){ 200.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    const Trundler *t = &field.items[0];
    const Rect box = trundler_rect(t);
    CHECK(trundlers_freeze(&field, k_nowhere) == 0);
    CHECK(trundlers_freeze(&field, box) == 1 && (t->events & TRUNDLER_EVENT_FROZEN));
    CHECK(trundlers_freeze(&field, box) == 0);                                        /* once */
    CHECK(trundlers_touching(&field, box) == -1);
    const float x = t->body.pos.x;
    trundlers_update(&field, &map);
    CHECK(t->body.pos.x == x && trundler_pose(t).frozen > 0.9f);
    bool thawed = false;
    for (int i = 0; i < (int)(FREEZE_SECONDS / TICK_DT) + 5 && !thawed; i++) {
        trundlers_update(&field, &map);
        thawed = (t->events & TRUNDLER_EVENT_THAWED) != 0;
    }
    CHECK(thawed && t->frozen == 0.0f);
    CHECK(trundlers_freeze(&field, trundler_rect(t)) == 1);
    CHECK(trundlers_strike(&field, trundler_rect(t), 1) == 1 && t->frozen == 0.0f);   /* a blow on the ice flings it and ends the freeze */
    CHECK(trundlers_freeze(&field, trundler_rect(t)) == 0);                           /* (it is no longer walking) */
    tilemap_free(&map);
}

static void test_the_pose_of_a_soldier_rocks_with_its_march_and_is_thrown_back_when_flung(void)
{
    TileMap map;
    flat_map(&map);
    TrundlerField field;
    trundlers_clear(&field);
    CHECK(trundlers_add(&field, (Vec2){ 200.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    Trundler *t = &field.items[0];
    float lean_min = 9.0f;
    float lean_max = -9.0f;
    for (int i = 0; i < 90; i++) {
        trundlers_update(&field, &map);
        const TrundlerPose pose = trundler_pose(t);
        lean_min = fminf(lean_min, pose.lean);
        lean_max = fmaxf(lean_max, pose.lean);
        CHECK(pose.lean >= -1.0f && pose.lean <= 1.0f && pose.key >= 0.0f && pose.key <= 1.0f && pose.frozen == 0.0f);
    }
    CHECK(lean_max - lean_min > 0.5f);
    CHECK(trundlers_stomp(&field, trundler_rect(t)) == 1);
    trundlers_update(&field, &map);
    CHECK(trundler_pose(t).lean == 1.0f);
    tilemap_free(&map);
}

static void test_soldiers_are_placed_on_flat_floor_a_gap_apart_and_thicker_towards_the_end(void)
{
    TileMap map;
    flat_map(&map);
    TrundlerField field;
    const int placed = trundlers_place(&field, &map, 4u, 10, 110, 100);
    CHECK(placed >= 4 && placed == trundlers_count(&field));
    int first_half = 0;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        if (field.items[i].active) {
            CHECK_NEAR(field.items[i].body.pos.y + field.items[i].body.size.y, FLOOR_Y, 0.001);
            first_half += field.items[i].home_x < 60.0f * TILE_SIZE ? 1 : 0;
        }
    }
    CHECK(first_half <= placed - first_half);                                         /* the crowd thickens along the stage */
    for (int col = 0; col < 120; col++) {
        tilemap_set(&map, col, 10, TILE_BRICK);                                       /* no air over the floor */
    }
    CHECK(trundlers_place(&field, &map, 4u, 10, 110, 100) == 0);
    for (int col = 0; col < 120; col++) {
        tilemap_set(&map, col, 10, TILE_EMPTY);
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);                                       /* and no floor at all */
    }
    CHECK(trundlers_place(&field, &map, 4u, 10, 110, 100) == 0);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 3000, 14));
    for (int col = 0; col < 3000; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    CHECK(trundlers_place(&field, &map, 4u, 10, 2990, 20) == MAX_TRUNDLERS);
    tilemap_free(&map);
}

/* ---- jumpers ---- */

static void test_a_jumper_sleeps_while_he_is_away_and_rattles_bursts_holds_and_closes_when_near(void)
{
    JumperField field;
    jumpers_clear(&field);
    CHECK(jumpers_count(&field) == 0);
    CHECK(jumpers_add(&field, (Vec2){ 300.0f, FLOOR_Y }, 6u));
    const Jumper *j = &field.items[0];
    CHECK(j->colour >= 0 && j->colour < JUMPER_COLOURS && j->state == JUMPER_RESTING);
    for (int i = 0; i < 300; i++) {
        jumpers_update(&field, 300.0f + JUMPER_NEAR_PX + 50.0f);                       /* he is far: it rests */
    }
    CHECK(j->state == JUMPER_RESTING && j->timer == 0.0f);
    bool seen[6] = { false, false, false, false, false, false };
    int rattles = 0;
    int bursts = 0;
    int closes = 0;
    for (int i = 0; i < (int)((JUMPER_REST_TIME + JUMPER_RATTLE_TIME + JUMPER_RISE_TIME + JUMPER_HOLD_TIME + JUMPER_FALL_TIME) * 2.2f / TICK_DT); i++) {
        jumpers_update(&field, 300.0f);
        seen[j->state] = true;
        rattles += (j->events & JUMPER_EVENT_RATTLE) ? 1 : 0;
        bursts += (j->events & JUMPER_EVENT_BURST) ? 1 : 0;
        closes += (j->events & JUMPER_EVENT_CLOSE) ? 1 : 0;
        const JumperPose pose = jumper_pose(j);
        CHECK(pose.extension >= 0.0f && pose.extension <= JUMPER_REACH_PX + 0.001f);
    }
    CHECK(seen[JUMPER_RESTING] && seen[JUMPER_RATTLING] && seen[JUMPER_RISING] && seen[JUMPER_HOLDING] && seen[JUMPER_FALLING]);
    CHECK(rattles >= 2 && bursts >= 2 && closes >= 1);                                 /* round and round while he stays */
}

static void test_a_jumper_pose_shakes_when_rattling_and_flings_its_lid_when_open(void)
{
    JumperField field;
    jumpers_clear(&field);
    CHECK(jumpers_add(&field, (Vec2){ 300.0f, FLOOR_Y }, 6u));
    Jumper *j = &field.items[0];
    JumperPose pose = jumper_pose(j);
    CHECK(pose.extension == 0.0f && pose.lid == 0.0f && pose.rattle == 0.0f && pose.knocked == 0.0f);
    j->state = JUMPER_RATTLING;
    j->timer = 0.2f;
    pose = jumper_pose(j);
    CHECK(pose.rattle != 0.0f && pose.lid == 0.0f && pose.extension == 0.0f);
    j->state = JUMPER_RISING;
    j->timer = JUMPER_RISE_TIME / 2.0f;
    pose = jumper_pose(j);
    CHECK(pose.lid == 1.0f && pose.extension > 0.0f && pose.extension < JUMPER_REACH_PX);
    j->state = JUMPER_HOLDING;
    CHECK_NEAR(jumper_pose(j).extension, JUMPER_REACH_PX, 0.001);
    j->state = JUMPER_FALLING;
    j->timer = JUMPER_FALL_TIME / 2.0f;
    CHECK(jumper_pose(j).extension > 0.0f && jumper_pose(j).extension < JUMPER_REACH_PX);
    j->state = JUMPER_KNOCKED;
    j->timer = 0.5f;
    CHECK(jumper_pose(j).knocked == 1.0f && jumper_pose(j).extension == JUMPER_REACH_PX);
}

static void test_only_the_head_of_an_open_jumper_can_be_struck_and_the_spring_shoves(void)
{
    JumperField field;
    jumpers_clear(&field);
    CHECK(jumpers_add(&field, (Vec2){ 300.0f, FLOOR_Y }, 6u));
    Jumper *j = &field.items[0];
    CHECK(jumper_spring_rect(j).h == 0.0f && jumper_head_rect(j).h == 0.0f);          /* shut: no spring, no head */
    CHECK(jumpers_strike(&field, jumper_crate_rect(j)) == 0);                         /* the closed crate does nothing */
    CHECK(jumpers_touching(&field, jumper_crate_rect(j)) == -1);
    j->state = JUMPER_HOLDING;
    const Rect spring = jumper_spring_rect(j);
    const Rect head = jumper_head_rect(j);
    CHECK(spring.h > 20.0f && head.y + head.h <= spring.y + 0.001f);                  /* the head sits on top of the spring */
    CHECK(jumpers_touching(&field, middle(spring)) == 0 && jumpers_touching(&field, k_nowhere) == -1);
    CHECK(jumpers_strike(&field, middle(spring)) == 0 && j->state == JUMPER_HOLDING);  /* a blow on the spring does nothing */
    CHECK(jumpers_strike(&field, k_nowhere) == 0);
    CHECK(jumpers_strike(&field, middle(head)) == 1);
    CHECK(j->state == JUMPER_KNOCKED && (j->events & JUMPER_EVENT_STRUCK));
    CHECK(jumpers_touching(&field, middle(spring)) == -1 && jumpers_strike(&field, middle(head)) == 0);
    CHECK(j->fly.vel.y < 0.0f && j->fly.vel.x != 0.0f);                               /* the whole toy is thrown at that instant: nothing waits before the throw */
    const float jy = j->feet.y;
    jumpers_update(&field, 300.0f);
    CHECK(j->active && j->feet.y < jy - 2.0f);                                        /* already in the air */
    for (int i = 0; i < 10; i++) {
        jumpers_update(&field, 300.0f);
    }
    CHECK(j->active && jumper_pose(j).knocked == 1.0f);                               /* head slumped as it flies off */
    for (int i = 0; i < 400 && j->active; i++) {
        jumpers_update(&field, 300.0f);
    }
    CHECK(jumpers_count(&field) == 0);                                                /* gone for good, out of sight (test_fling.c) */
}

static void test_a_frozen_jumper_stops_where_it_is_and_does_not_shove(void)
{
    JumperField field;
    jumpers_clear(&field);
    CHECK(jumpers_add(&field, (Vec2){ 300.0f, FLOOR_Y }, 6u));
    Jumper *j = &field.items[0];
    j->state = JUMPER_HOLDING;
    CHECK(jumpers_freeze(&field, k_nowhere) == 0);
    CHECK(jumpers_freeze(&field, middle(jumper_spring_rect(j))) == 1 && (j->events & JUMPER_EVENT_FROZEN));
    CHECK(jumpers_freeze(&field, middle(jumper_head_rect(j))) == 0);                  /* once */
    CHECK(jumpers_touching(&field, middle(jumper_spring_rect(j))) == -1);
    CHECK(jumper_pose(j).frozen > 0.9f);
    j->state = JUMPER_RATTLING;
    j->timer = 0.2f;
    CHECK(jumper_pose(j).rattle == 0.0f);                                             /* a frozen crate does not shake */
    jumpers_update(&field, 300.0f);
    CHECK(j->state == JUMPER_RATTLING);
    bool thawed = false;
    for (int i = 0; i < (int)(FREEZE_SECONDS / TICK_DT) + 5 && !thawed; i++) {
        jumpers_update(&field, 300.0f);
        thawed = (j->events & JUMPER_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    CHECK(jumpers_freeze(&field, middle(jumper_head_rect(j))) >= 0);
    j->frozen = 0.0f;
    CHECK(jumpers_freeze(&field, jumper_crate_rect(j)) == 1);                         /* the crate itself can be frozen too */
    j->frozen = 0.0f;
    j->state = JUMPER_HOLDING;
    j->frozen = 0.0f;
    CHECK(jumpers_strike(&field, middle(jumper_head_rect(j))) == 1);
    j->frozen = 0.0f;
    CHECK(jumpers_freeze(&field, jumper_crate_rect(j)) == 0);                         /* a knocked-out one is not frozen */
}

static void test_jumpers_are_placed_on_flat_floor_and_thicker_towards_the_end(void)
{
    TileMap map;
    flat_map(&map);
    JumperField field;
    const int placed = jumpers_place(&field, &map, 4u, 10, 110, 100);
    CHECK(placed >= 3 && placed == jumpers_count(&field));
    for (int i = 0; i < MAX_JUMPERS; i++) {
        if (field.items[i].active) {
            CHECK_NEAR(field.items[i].feet.y, FLOOR_Y, 0.001);
        }
    }
    for (int col = 0; col < 120; col++) {
        tilemap_set(&map, col, 8, TILE_BRICK);                                        /* not JUMPER_AIR_ROWS of air for the spring */
    }
    CHECK(jumpers_place(&field, &map, 4u, 10, 110, 100) == 0);
    for (int col = 0; col < 120; col++) {
        tilemap_set(&map, col, 8, TILE_EMPTY);
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    CHECK(jumpers_place(&field, &map, 4u, 10, 110, 100) == 0);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 4000, 14));
    for (int col = 0; col < 4000; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    CHECK(jumpers_place(&field, &map, 4u, 10, 3990, 20) == MAX_JUMPERS);
    tilemap_free(&map);
    JumperField full;
    jumpers_clear(&full);
    for (int i = 0; i < MAX_JUMPERS; i++) {
        CHECK(jumpers_add(&full, (Vec2){ (float)i, FLOOR_Y }, (uint32_t)i));
    }
    CHECK(!jumpers_add(&full, (Vec2){ 0.0f, FLOOR_Y }, 1u));
}

/* ---- chuggers ---- */

static void test_a_chugger_idles_whistles_charges_the_whole_track_and_comes_back(void)
{
    ChuggerField field;
    chuggers_clear(&field);
    CHECK(chuggers_count(&field) == 0);
    CHECK(chuggers_add(&field, 100.0f, FLOOR_Y, FACING_RIGHT, 2u));
    const Chugger *c = &field.items[0];
    CHECK(c->state == CHUGGER_IDLE && c->hits_left == CHUGGER_HITS && c->body.pos.x == 100.0f);
    CHECK_NEAR(c->rail_right - c->rail_left, CHUGGER_RAIL_COLS * TILE_SIZE - CHUGGER_WIDTH, 0.001);
    int whistles = 0;
    int charges = 0;
    int arrivals = 0;
    int sparks = 0;
    bool seen[5] = { false, false, false, false, false };
    float least = 1e9f;
    float most = 0.0f;
    for (int i = 0; i < (int)(40.0f / TICK_DT); i++) {
        chuggers_update(&field);
        seen[c->state] = true;
        whistles += (c->events & CHUGGER_EVENT_WHISTLE) ? 1 : 0;
        charges += (c->events & CHUGGER_EVENT_CHARGE) ? 1 : 0;
        arrivals += (c->events & CHUGGER_EVENT_ARRIVE) ? 1 : 0;
        sparks += (c->events & CHUGGER_EVENT_SPARK) ? 1 : 0;
        least = fminf(least, c->body.pos.x);
        most = fmaxf(most, c->body.pos.x);
        CHECK(c->body.pos.x >= c->rail_left - 0.01f && c->body.pos.x <= c->rail_right + 0.01f);      /* never leaves the rail */
    }
    CHECK(seen[CHUGGER_IDLE] && seen[CHUGGER_WHISTLING] && seen[CHUGGER_CHARGING] && !seen[CHUGGER_STUNNED]);
    CHECK(whistles >= 4 && charges >= 4 && arrivals >= 4 && sparks > 10);
    CHECK_NEAR(least, c->rail_left, 0.01);
    CHECK_NEAR(most, c->rail_right, 0.01);                                            /* it runs the whole track, both ways */
}

static void test_a_chugger_facing_left_begins_at_the_right_end_of_its_track(void)
{
    ChuggerField field;
    chuggers_clear(&field);
    CHECK(chuggers_add(&field, 100.0f, FLOOR_Y, FACING_LEFT, 2u));
    CHECK_NEAR(field.items[0].body.pos.x, field.items[0].rail_right, 0.001);
    for (int i = 1; i < MAX_CHUGGERS; i++) {
        CHECK(chuggers_add(&field, 100.0f, FLOOR_Y, FACING_LEFT, (uint32_t)i));
    }
    CHECK(!chuggers_add(&field, 100.0f, FLOOR_Y, FACING_LEFT, 1u));
}

static void test_only_the_roof_counts_the_first_blow_stuns_and_the_second_ends_it(void)
{
    ChuggerField field;
    chuggers_clear(&field);
    CHECK(chuggers_add(&field, 100.0f, FLOOR_Y, FACING_RIGHT, 2u));
    Chugger *c = &field.items[0];
    const Rect roof = chugger_roof_rect(c);
    const Rect body = chugger_rect(c);
    CHECK(roof.h == CHUGGER_ROOF_PX && roof.y == body.y);
    const Rect belly = { body.x + 4.0f, body.y + body.h - 4.0f, 4.0f, 3.0f };
    CHECK(chuggers_strike(&field, k_nowhere) == 0);
    CHECK(chuggers_strike(&field, belly) == 0 && (c->events & CHUGGER_EVENT_CLANK) && c->hits_left == CHUGGER_HITS);
    CHECK(chuggers_strike(&field, middle(roof)) == 1);
    CHECK(c->state == CHUGGER_STUNNED && c->hits_left == CHUGGER_HITS - 1 && (c->events & CHUGGER_EVENT_HIT));
    CHECK(chuggers_strike(&field, middle(roof)) == 0);                                /* stunned: not counted again at once */
    CHECK(chuggers_touching(&field, body) == -1);                                     /* a stunned one is harmless */
    const float shake = chugger_pose(c).shake;                                         /* stunned, it shudders: the picture changes every tick */
    chuggers_update(&field);
    CHECK(chugger_pose(c).shake != shake);
    for (int i = 0; i < (int)(CHUGGER_STUN_TIME / TICK_DT) + 3; i++) {
        chuggers_update(&field);
    }
    CHECK(c->state == CHUGGER_IDLE);                                                  /* it recovers */
    CHECK(chuggers_strike(&field, middle(chugger_roof_rect(c))) == 1);
    CHECK(c->state == CHUGGER_DOWN);
    CHECK(chuggers_strike(&field, middle(chugger_roof_rect(c))) == 0);
    CHECK(chuggers_freeze(&field, chugger_rect(c)) == 0);
    CHECK(c->body.vel.y < 0.0f && c->body.vel.x != 0.0f);                             /* the whole engine is thrown at that instant: nothing waits before the throw */
    const float cy = c->body.pos.y;
    for (int i = 0; i < 24; i++) {
        chuggers_update(&field);
    }
    CHECK(c->active && c->body.pos.y != cy);                                          /* still flying */
    for (int i = 0; i < 400 && c->active; i++) {
        chuggers_update(&field);
    }
    CHECK(chuggers_count(&field) == 0);
}

static void test_a_charging_chugger_is_harmful_all_over_and_an_idle_one_only_at_the_front(void)
{
    ChuggerField field;
    chuggers_clear(&field);
    CHECK(chuggers_add(&field, 100.0f, FLOOR_Y, FACING_RIGHT, 2u));
    Chugger *c = &field.items[0];
    const Rect body = chugger_rect(c);
    const Rect back = { body.x + 1.0f, body.y + body.h - 6.0f, 4.0f, 4.0f };
    const Rect front = { body.x + body.w - 4.0f, body.y + body.h - 6.0f, 4.0f, 4.0f };
    const Rect roof = { body.x + 8.0f, body.y + 1.0f, 4.0f, 4.0f };
    CHECK(chuggers_touching(&field, back) == -1 && chuggers_touching(&field, roof) == -1);   /* idle: only the cowcatcher */
    CHECK(chuggers_touching(&field, front) == 0);
    c->state = CHUGGER_WHISTLING;
    CHECK(chuggers_touching(&field, front) == 0 && chuggers_touching(&field, back) == -1);
    c->state = CHUGGER_CHARGING;
    CHECK(chuggers_touching(&field, back) == 0 && chuggers_touching(&field, roof) == 0);     /* charging: every part of it */
    c->facing = -1;
    c->state = CHUGGER_IDLE;
    const Rect catcher_left = { body.x, body.y + body.h - 6.0f, 4.0f, 4.0f };
    CHECK(chuggers_touching(&field, catcher_left) == 0);                              /* the spikes are at the end it faces */
    CHECK(chuggers_touching(&field, k_nowhere) == -1);
    c->state = CHUGGER_DOWN;
    CHECK(chuggers_touching(&field, front) == -1);
}

static void test_a_frozen_chugger_stops_and_a_blow_ends_the_ice(void)
{
    ChuggerField field;
    chuggers_clear(&field);
    CHECK(chuggers_add(&field, 100.0f, FLOOR_Y, FACING_RIGHT, 2u));
    Chugger *c = &field.items[0];
    c->state = CHUGGER_CHARGING;
    CHECK(chuggers_freeze(&field, k_nowhere) == 0);
    CHECK(chuggers_freeze(&field, chugger_rect(c)) == 1 && (c->events & CHUGGER_EVENT_FROZEN));
    CHECK(chuggers_freeze(&field, chugger_rect(c)) == 0);
    CHECK(chuggers_touching(&field, chugger_rect(c)) == -1);
    const float x = c->body.pos.x;
    chuggers_update(&field);
    CHECK(c->body.pos.x == x && chugger_pose(c).frozen > 0.9f && chugger_pose(c).shake == 0.0f);
    bool thawed = false;
    for (int i = 0; i < (int)(FREEZE_SECONDS / TICK_DT) + 5 && !thawed; i++) {
        chuggers_update(&field);
        thawed = (c->events & CHUGGER_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    CHECK(chuggers_freeze(&field, chugger_rect(c)) == 1);
    CHECK(chuggers_strike(&field, middle(chugger_roof_rect(c))) == 1 && c->frozen == 0.0f);     /* a blow breaks the ice */
}

static void test_the_pose_of_a_chugger_puffs_shakes_and_turns_its_wheels(void)
{
    ChuggerField field;
    chuggers_clear(&field);
    CHECK(chuggers_add(&field, 100.0f, FLOOR_Y, FACING_RIGHT, 2u));
    Chugger *c = &field.items[0];
    ChuggerPose pose = chugger_pose(c);
    CHECK(pose.puff == 0.0f && pose.shake == 0.0f && pose.wheels == 0.0f);
    c->state = CHUGGER_WHISTLING;
    c->timer = CHUGGER_WHISTLE_TIME;
    CHECK(chugger_pose(c).puff == 1.0f);
    c->state = CHUGGER_CHARGING;
    c->travelled = 1.0f;
    pose = chugger_pose(c);
    CHECK(pose.shake != 0.0f && pose.wheels > 0.0f);
    c->state = CHUGGER_STUNNED;
    c->timer = 0.04f;
    CHECK(chugger_pose(c).shake != 0.0f);
}

static void test_tracks_are_laid_on_plain_ground_only(void)
{
    TileMap map;
    flat_map(&map);
    ChuggerField field;
    const int placed = chuggers_place(&field, &map, 4u, 10, 110, 100);
    CHECK(placed >= 1 && placed == chuggers_count(&field));
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        if (field.items[i].active) {
            CHECK_NEAR(field.items[i].body.pos.y + field.items[i].body.size.y, FLOOR_Y, 0.001);
            CHECK(field.items[i].rail_right <= 110.0f * TILE_SIZE + CHUGGER_RAIL_COLS * TILE_SIZE);
        }
    }
    for (int col = 10; col < 110; col += 2) {
        tilemap_set(&map, col, 12, TILE_BELT);                                        /* belts and bumps are no track */
        tilemap_set(&map, col + 1, 11, TILE_BRICK);
    }
    CHECK(chuggers_place(&field, &map, 4u, 10, 110, 100) == 0);
    for (int col = 0; col < 120; col++) {
        tilemap_set(&map, col, 11, TILE_EMPTY);
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    CHECK(chuggers_place(&field, &map, 4u, 10, 110, 100) == 0);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 4000, 14));
    for (int col = 0; col < 4000; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    CHECK(chuggers_place(&field, &map, 4u, 10, 3990, 20) == MAX_CHUGGERS);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 120, 14));
    for (int col = 0; col < 120; col++) {
        tilemap_set(&map, col, 12 + (col / 6) % 2, TILE_GROUND);                      /* ground in steps: the rows differ along the track */
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    CHECK(chuggers_place(&field, &map, 4u, 10, 110, 100) == 0);
    tilemap_free(&map);
}

/* ---- the Yo-Yo itself ---- */

static void test_a_yoyo_is_thrown_out_four_tiles_and_snaps_back_to_the_hand(void)
{
    Yoyo yoyo;
    yoyo_clear(&yoyo);
    CHECK(yoyo.state == YOYO_HELD && !yoyo_striking(&yoyo));
    const Vec2 hand = { 100.0f, 150.0f };
    CHECK(yoyo_throw(&yoyo, hand, -3));
    CHECK((yoyo.events & YOYO_EVENT_THROW) != 0 && yoyo.dir == -1 && yoyo_striking(&yoyo));
    CHECK(!yoyo_throw(&yoyo, hand, 1));                                               /* it is out already */
    yoyo.events = 0;
    float farthest = 0.0f;
    bool went_back = false;
    bool caught = false;
    for (int i = 0; i < 120 && !caught; i++) {
        yoyo.events = 0;
        yoyo_update(&yoyo, hand, false);
        farthest = fmaxf(farthest, hand.x - yoyo.pos.x);
        went_back = went_back || yoyo.state == YOYO_BACK;
        CHECK(yoyo.pos.y == hand.y);
        caught = (yoyo.events & YOYO_EVENT_CATCH) != 0;
    }
    CHECK(caught && went_back && yoyo.state == YOYO_HELD && yoyo.cooldown > 0.0f);
    CHECK_NEAR(farthest, YOYO_RANGE_PX, 0.001);
    CHECK(!yoyo_throw(&yoyo, hand, 1));                                               /* cooling down */
    for (int i = 0; i < (int)(YOYO_COOLDOWN / TICK_DT) + 2; i++) {
        yoyo_update(&yoyo, hand, false);
    }
    CHECK(yoyo_throw(&yoyo, hand, 1) && yoyo.dir == 1);
    yoyo.events = 0;
    yoyo_update(&yoyo, hand, false);
    CHECK(yoyo_direction(&yoyo) == 1);
    yoyo.state = YOYO_BACK;
    CHECK(yoyo_direction(&yoyo) == -1);                                               /* what it strikes on the way back is flung back */
    const Rect box = yoyo_rect(&yoyo);
    CHECK_NEAR(box.w, YOYO_SIZE, 0.001);
}

static void test_a_yoyo_in_the_hand_follows_it_and_does_not_strike(void)
{
    Yoyo yoyo;
    yoyo_clear(&yoyo);
    yoyo_update(&yoyo, (Vec2){ 40.0f, 60.0f }, true);
    CHECK(yoyo.pos.x == 40.0f && yoyo.pos.y == 60.0f && !yoyo_striking(&yoyo));
}

static void test_holding_fire_after_the_throw_spins_it_round_him_and_letting_go_snaps_it_back(void)
{
    Yoyo yoyo;
    yoyo_clear(&yoyo);
    const Vec2 hand = { 100.0f, 150.0f };
    CHECK(yoyo_throw(&yoyo, hand, 1));
    bool spun = false;
    for (int i = 0; i < 40; i++) {
        yoyo.events = 0;
        yoyo_update(&yoyo, hand, true);
        spun = spun || (yoyo.events & YOYO_EVENT_SPIN) != 0;
    }
    CHECK(spun && yoyo.state == YOYO_SPIN);
    float least = 1e9f;
    float most = -1e9f;
    for (int i = 0; i < 60; i++) {
        yoyo_update(&yoyo, hand, true);
        const float d = hypotf(yoyo.pos.x - hand.x, yoyo.pos.y - hand.y);
        CHECK_NEAR(d, YOYO_SPIN_RADIUS_PX, 0.01);                                     /* a circle round his hand */
        least = fminf(least, yoyo.pos.y);
        most = fmaxf(most, yoyo.pos.y);
    }
    CHECK(most - least > YOYO_SPIN_RADIUS_PX);
    yoyo_update(&yoyo, hand, false);
    CHECK(yoyo.state == YOYO_BACK);                                                   /* let go: it snaps back */
    bool caught = false;
    for (int i = 0; i < 60 && !caught; i++) {
        yoyo.events = 0;
        yoyo_update(&yoyo, hand, false);
        caught = (yoyo.events & YOYO_EVENT_CATCH) != 0;
    }
    CHECK(caught);
}

static void test_a_spinning_yoyo_winds_down_after_its_longest_time_and_a_left_throw_spins_the_other_way(void)
{
    Yoyo yoyo;
    yoyo_clear(&yoyo);
    const Vec2 hand = { 100.0f, 150.0f };
    CHECK(yoyo_throw(&yoyo, hand, -1));
    bool spun = false;
    for (int i = 0; i < (int)(YOYO_SPIN_MAX_TIME / TICK_DT) + 60; i++) {
        yoyo_update(&yoyo, hand, true);
        spun = spun || yoyo.state == YOYO_SPIN;
        if (spun && yoyo.state != YOYO_SPIN) {
            break;
        }
    }
    CHECK(spun && yoyo.state == YOYO_BACK);                                           /* even held, it winds down */
    CHECK(yoyo.spin_time >= YOYO_SPIN_MAX_TIME - 0.05f);
    for (int i = 0; i < 40; i++) {
        yoyo_update(&yoyo, hand, true);                                               /* still held: it is caught and does not start again by itself */
    }
    CHECK(yoyo.state == YOYO_HELD);
    CHECK(yoyo.dir == -1 || yoyo.dir == 1);
    Yoyo right;
    yoyo_clear(&right);
    CHECK(yoyo_throw(&right, hand, 1));
    for (int i = 0; i < 30; i++) {
        yoyo_update(&right, hand, true);
    }
    const float a0 = right.angle;
    yoyo_update(&right, hand, true);
    CHECK(right.angle > a0);
    Yoyo left;
    yoyo_clear(&left);
    CHECK(yoyo_throw(&left, hand, -1));
    for (int i = 0; i < 30; i++) {
        yoyo_update(&left, hand, true);
    }
    const float b0 = left.angle;
    yoyo_update(&left, hand, true);
    CHECK(left.angle < b0);
}

/* ---- the rules ---- */

static void test_the_workshop_rules_run_only_in_the_workshop(void)
{
    Game game;
    workshop_game(&game);
    CHECK(game.params.theme == LEVEL_THEME_WORKSHOP && game.has_goal);
    CHECK(trundlers_add(&game.workshop.trundlers, (Vec2){ 200.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    const float x = game.workshop.trundlers.items[0].body.pos.x;
    game_update_workshop(&game);
    CHECK(game.workshop.trundlers.items[0].body.pos.x != x);
    game_free(&game);
    const LevelParams plain = level_params_for_difficulty(0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &plain));
    CHECK(trundlers_add(&game.workshop.trundlers, (Vec2){ 200.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    const float y = game.workshop.trundlers.items[0].body.pos.x;
    game_update_workshop(&game);
    game_shove_player_from_workshop(&game);
    CHECK(game.workshop.trundlers.items[0].body.pos.x == y);                          /* the forest has none of it */
    CHECK(!game_in_boiler(&game));
    game_free(&game);
}

static void test_walking_into_a_soldier_a_toy_a_jet_a_plate_a_spring_or_a_locomotive_shoves_him(void)
{
    Game game;
    workshop_game(&game);
    run_for(&game, 0u, 4);
    const Rect me = body_rect(&game.player.body);
    const float mid_x = me.x + me.w / 2.0f;
    const float feet = me.y + me.h;
    Workshop *w = &game.workshop;

    CHECK(trundlers_add(&w->trundlers, (Vec2){ mid_x - 3.0f, feet }, FACING_RIGHT, 1u));
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_workshop(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    trundlers_clear(&w->trundlers);
    CHECK(trundlers_add(&w->trundlers, (Vec2){ mid_x, feet }, FACING_RIGHT, 1u));      /* dead centre: shoved away from its facing */
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_trundlers(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    trundlers_clear(&w->trundlers);
    CHECK(trundlers_add(&w->trundlers, (Vec2){ mid_x + 3.0f, feet }, FACING_LEFT, 1u));
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_trundlers(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    trundlers_clear(&w->trundlers);

    CHECK(rollers_add_chute(&w->rollers, (Vec2){ mid_x, 8.0f * TILE_SIZE }, 1, 0.0f));
    CHECK(rollers_drop(&w->rollers, 0, 1u));
    w->rollers.items[0].body.pos = (Vec2){ mid_x - 12.0f, feet - 8.0f };               /* left of him: shoved right */
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_rollers(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    w->rollers.items[0].body.pos = (Vec2){ mid_x + 4.0f, feet - 8.0f };
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_rollers(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    rollers_clear(&w->rollers);

    CHECK(steams_add(&w->steams, (Vec2){ mid_x - 3.0f, feet }, STEAM_PERIOD - 0.3f, false));   /* bursting, he is right of its middle */
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_machines(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    steams_clear(&w->steams);
    CHECK(steams_add(&w->steams, (Vec2){ mid_x + 3.0f, feet }, STEAM_PERIOD - 0.3f, false));
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_machines(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    steams_clear(&w->steams);

    CHECK(presses_add(&w->presses, (Vec2){ mid_x - 3.0f, feet }, PRESS_WAIT_TIME + PRESS_WARN_TIME + 0.1f));
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_machines(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    presses_clear(&w->presses);
    CHECK(presses_add(&w->presses, (Vec2){ mid_x + 3.0f, feet }, PRESS_WAIT_TIME + PRESS_WARN_TIME + 0.1f));
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_machines(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    presses_clear(&w->presses);

    CHECK(jumpers_add(&w->jumpers, (Vec2){ mid_x + 4.0f, feet }, 1u));
    w->jumpers.items[0].state = JUMPER_HOLDING;
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_jumpers(&game);
    game.player.body.pos.y = feet - 60.0f - me.h;                                     /* the spring reaches up to the height of his body */
    jumpers_clear(&w->jumpers);
    game.player.body.pos.y = me.y;
    CHECK(jumpers_add(&w->jumpers, (Vec2){ mid_x - 4.0f, feet + 10.0f }, 1u));
    w->jumpers.items[0].state = JUMPER_HOLDING;
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_jumpers(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    jumpers_clear(&w->jumpers);

    CHECK(chuggers_add(&w->chuggers, mid_x - 20.0f, feet, FACING_RIGHT, 1u));
    w->chuggers.items[0].state = CHUGGER_CHARGING;
    w->chuggers.items[0].body.pos.x = mid_x - 20.0f;
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_chuggers(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    w->chuggers.items[0].body.pos.x = mid_x - 10.0f;                                  /* he is right of its middle... */
    chuggers_clear(&w->chuggers);
    CHECK(chuggers_add(&w->chuggers, mid_x - 4.0f, feet, FACING_RIGHT, 1u));
    w->chuggers.items[0].state = CHUGGER_CHARGING;
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_chuggers(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    game_free(&game);
}

static void test_the_shove_rules_do_nothing_when_nothing_touches_him(void)
{
    Game game;
    workshop_game(&game);
    run_for(&game, 0u, 4);
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_workshop(&game);
    CHECK(game.player.stagger_timer == 0.0f);
    game_free(&game);
}

static void test_a_belt_carries_him_a_soldier_and_a_toy_but_not_while_he_is_in_the_air(void)
{
    Game game;
    workshop_game(&game);
    CHECK(belts_lay(&game.workshop.belts, &game.map, 12, 2, 60, 1, BELT_SPEED_FAST, false));
    run_for(&game, 0u, 30);
    const float x0 = game.player.body.pos.x;
    run_for(&game, 0u, 60);
    CHECK(game.player.body.pos.x - x0 > BELT_SPEED_FAST * 0.7f);                      /* a second on the belt carried him along */
    CHECK(trundlers_add(&game.workshop.trundlers, (Vec2){ 30.0f * TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 1u));
    const float home = game.workshop.trundlers.items[0].home_x;
    CHECK(rollers_add_chute(&game.workshop.rollers, (Vec2){ 40.5f * TILE_SIZE, 8.0f * TILE_SIZE }, 1, 0.0f));
    CHECK(rollers_drop(&game.workshop.rollers, 0, 1u));
    const float toy = game.workshop.rollers.items[0].body.pos.x;
    run_for(&game, 0u, 60);
    CHECK(game.workshop.trundlers.items[0].home_x > home + 20.0f);                    /* its patrol is carried with it */
    CHECK(game.workshop.rollers.items[0].body.pos.x > toy + 40.0f);
    game.player.on_ground = false;
    const float air = game.player.body.pos.x;
    game_update_belts(&game);
    CHECK(game.player.body.pos.x == air);                                              /* a belt carries only what stands on it */
    game.workshop.trundlers.items[0].frozen = 3.0f;                                   /* a frozen soldier is not carried */
    const float h2 = game.workshop.trundlers.items[0].home_x;
    game_update_belts(&game);
    CHECK(game.workshop.trundlers.items[0].home_x == h2);
    game_free(&game);
}

static void test_a_catwalk_carries_him_and_a_lift_raises_him_and_he_can_jump_up_through_it(void)
{
    Game game;
    workshop_game(&game);
    const float top = FLOOR_Y - 48.0f;
    CHECK(movers_add(&game.workshop.movers, MOVER_CATWALK, (Vec2){ 40.0f, top }, (Vec2){ 140.0f, top }, 48.0f, 0.0f));
    game.player.body.pos = (Vec2){ 52.0f, top - game.player.body.size.y - 4.0f };
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    game.workshop.rider_bottom = game.player.body.pos.y + game.player.body.size.y;
    run_for(&game, 0u, 80);
    CHECK(game.player.on_ground);
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, game.workshop.movers.items[0].pos.y, 1.5);
    CHECK(game.player.body.pos.x > 55.0f);                                            /* it carried him along its rail */
    game.player.climbing = true;                                                      /* on a ladder: nothing carries him */
    const float y = game.player.body.pos.y;
    game_update_movers(&game);
    CHECK(game.player.body.pos.y == y);
    game.player.climbing = false;
    game.player.body.vel.y = -200.0f;                                                 /* rising through it */
    game_update_movers(&game);
    CHECK(game.player.body.vel.y == -200.0f);
    game_free(&game);
}

static void test_the_yoyo_is_thrown_by_the_hand_it_is_in_and_cleared_when_not_held(void)
{
    Game game;
    workshop_game(&game);
    run_for(&game, 0u, 4);
    game.yoyo.state = YOYO_OUT;
    game.player.has_lantern = false;
    game.player.yoyo_throw = true;
    game_update_yoyo(&game, &(Input){ 0 });
    CHECK(game.yoyo.state == YOYO_HELD && !game.player.yoyo_throw);                    /* no Yo-Yo in his hand: nothing */
    game.player.has_lantern = true;
    game.player.lantern_is_yoyo = true;
    game.player.yoyo_throw = true;
    game.player.facing = FACING_LEFT;
    game_update_yoyo(&game, &(Input){ 0 });
    CHECK(game.yoyo.state == YOYO_OUT && game.yoyo.dir == -1 && (game.yoyo.events & YOYO_EVENT_THROW));
    CHECK(!game.player.yoyo_throw);
    Input held = { 0 };
    input_update(&held, BUTTON_FIRE);
    for (int i = 0; i < 40; i++) {
        game_update_yoyo(&game, &held);
    }
    CHECK(game.yoyo.state == YOYO_SPIN);
    game_free(&game);
}

static void test_a_thrown_yoyo_turns_a_valve_and_the_vents_of_its_group_shut(void)
{
    Game game;
    workshop_game(&game);
    CHECK(steams_add(&game.workshop.steams, (Vec2){ 300.0f, FLOOR_Y }, 0.0f, false));
    CHECK(steams_add(&game.workshop.steams, (Vec2){ 400.0f, FLOOR_Y }, 0.0f, false));
    game.workshop.steams.items[0].group = 0;
    game.workshop.steams.items[1].group = 1;
    CHECK(valves_add(&game.workshop.valves, (Vec2){ 200.0f, FLOOR_Y - 16.0f }, 0, false));
    game_update_valves(&game);
    CHECK(game.workshop.valves.items[0].spin == 0.0f);                                /* nothing turns it by itself, or a fist */
    yoyo_out_at(&game, (Vec2){ 200.0f, FLOOR_Y - 16.0f }, 1);
    game_update_valves(&game);
    CHECK(game.workshop.valves.items[0].spin > 0.0f && (game.yoyo.events & YOYO_EVENT_HIT));
    CHECK(steam_state(&game.workshop.steams.items[0]) == STEAM_SHUT);
    CHECK(steam_state(&game.workshop.steams.items[1]) != STEAM_SHUT);                 /* only its own group */
    game_free(&game);
}

static void test_the_yoyo_strikes_every_workshop_creature_like_the_fist(void)
{
    Game game;
    workshop_game(&game);
    Workshop *w = &game.workshop;

    CHECK(trundlers_add(&w->trundlers, (Vec2){ 300.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    yoyo_out_at(&game, (Vec2){ 300.0f, FLOOR_Y - 8.0f }, 1);
    game_update_trundlers(&game);
    CHECK(w->trundlers.items[0].state == TRUNDLER_FLUNG && (game.yoyo.events & YOYO_EVENT_HIT));

    game.yoyo.events = 0;
    CHECK(jumpers_add(&w->jumpers, (Vec2){ 400.0f, FLOOR_Y }, 1u));
    w->jumpers.items[0].state = JUMPER_HOLDING;
    game.yoyo.pos = centre(jumper_head_rect(&w->jumpers.items[0]));
    game_update_jumpers(&game);
    CHECK(w->jumpers.items[0].state == JUMPER_KNOCKED && (game.yoyo.events & YOYO_EVENT_HIT));

    game.yoyo.events = 0;
    CHECK(chuggers_add(&w->chuggers, 500.0f, FLOOR_Y, FACING_RIGHT, 1u));
    game.yoyo.pos = (Vec2){ w->chuggers.items[0].body.pos.x + 10.0f, w->chuggers.items[0].body.pos.y + 2.0f };
    game_update_chuggers(&game);
    CHECK(w->chuggers.items[0].hits_left == CHUGGER_HITS - 1 && (game.yoyo.events & YOYO_EVENT_HIT));

    game.yoyo.events = 0;
    CHECK(rollers_add_chute(&w->rollers, (Vec2){ 600.0f, 8.0f * TILE_SIZE }, 1, 0.0f));
    CHECK(rollers_drop(&w->rollers, 0, 1u));
    game.yoyo.pos = centre(roller_rect(&w->rollers.items[0]));
    game_update_rollers(&game);
    CHECK(w->rollers.items[0].popped > 0.0f && (game.yoyo.events & YOYO_EVENT_HIT));

    game.yoyo.events = 0;
    game.yoyo.state = YOYO_HELD;                                                      /* in his hand it strikes nothing */
    CHECK(trundlers_add(&w->trundlers, (Vec2){ 300.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    game.yoyo.pos = (Vec2){ 300.0f, FLOOR_Y - 8.0f };
    game_update_trundlers(&game);
    CHECK(w->trundlers.items[1].state == TRUNDLER_WALKING && game.yoyo.events == 0);
    game_free(&game);
}

static void test_every_other_striker_handles_every_workshop_creature(void)
{
    Game game;
    workshop_game(&game);
    run_for(&game, 0u, 4);
    Workshop *w = &game.workshop;
    Player *player = &game.player;
    const Rect me = body_rect(&player->body);

    /* The fist, on all of them in turn. */
    player->facing = FACING_RIGHT;
    player->punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    Rect fist;
    CHECK(player_fist_rect(player, &fist));
    CHECK(trundlers_add(&w->trundlers, (Vec2){ fist.x + fist.w / 2.0f, fist.y + fist.h + 2.0f }, FACING_RIGHT, 1u));
    CHECK(jumpers_add(&w->jumpers, (Vec2){ fist.x + fist.w / 2.0f, FLOOR_Y }, 1u));
    w->jumpers.items[0].state = JUMPER_HOLDING;
    w->jumpers.items[0].feet.y = fist.y + fist.h / 2.0f + JUMPER_BOX_HEIGHT + JUMPER_REACH_PX + JUMPER_HEAD_SIZE / 2.0f;
    CHECK(chuggers_add(&w->chuggers, fist.x - 4.0f, fist.y + CHUGGER_HEIGHT - 2.0f, FACING_RIGHT, 1u));
    CHECK(rollers_add_chute(&w->rollers, (Vec2){ fist.x, fist.y - 20.0f }, 1, 0.0f));
    CHECK(rollers_drop(&w->rollers, 0, 1u));
    w->rollers.items[0].body.pos = (Vec2){ fist.x, fist.y };
    game_update_trundlers(&game);
    game_update_jumpers(&game);
    game_update_chuggers(&game);
    game_update_rollers(&game);
    CHECK(w->trundlers.items[0].state == TRUNDLER_FLUNG);
    CHECK(w->jumpers.items[0].state == JUMPER_KNOCKED);
    CHECK(w->chuggers.items[0].hits_left < CHUGGER_HITS);
    CHECK(w->rollers.items[0].popped > 0.0f);
    player->punch_timer = 0.0f;

    /* A somersault: it flings what its body meets, and lands on a soldier, a jack-in-the-box and a locomotive for a bounce. */
    trundlers_clear(&w->trundlers);
    jumpers_clear(&w->jumpers);
    chuggers_clear(&w->chuggers);
    rollers_clear(&w->rollers);
    player->somersaulting = true;
    player->body.pos.y -= 60.0f;
    player->body.vel = (Vec2){ 0.0f, 200.0f };
    Rect stomp;
    CHECK(player_stomp_rect(player, &stomp));
    CHECK(trundlers_add(&w->trundlers, (Vec2){ stomp.x + stomp.w / 2.0f, stomp.y + stomp.h + 4.0f }, FACING_RIGHT, 1u));
    game_update_trundlers(&game);
    CHECK(w->trundlers.items[0].state == TRUNDLER_FLUNG && player->body.vel.y == -TRUNDLER_STOMP_BOUNCE);
    player->body.vel = (Vec2){ -30.0f, -50.0f };
    trundlers_clear(&w->trundlers);
    CHECK(trundlers_add(&w->trundlers, (Vec2){ player->body.pos.x + 6.0f, player->body.pos.y + player->body.size.y }, FACING_RIGHT, 1u));
    game_update_trundlers(&game);
    CHECK(w->trundlers.items[0].state == TRUNDLER_FLUNG && w->trundlers.items[0].body.vel.x < 0.0f);
    player->body.vel = (Vec2){ 30.0f, -50.0f };
    trundlers_clear(&w->trundlers);
    CHECK(trundlers_add(&w->trundlers, (Vec2){ player->body.pos.x + 6.0f, player->body.pos.y + player->body.size.y }, FACING_RIGHT, 1u));
    game_update_trundlers(&game);
    CHECK(w->trundlers.items[0].state == TRUNDLER_FLUNG && w->trundlers.items[0].body.vel.x > 0.0f);
    player->body.vel = (Vec2){ 0.0f, -50.0f };
    trundlers_clear(&w->trundlers);
    CHECK(trundlers_add(&w->trundlers, (Vec2){ player->body.pos.x + 6.0f, player->body.pos.y + player->body.size.y }, FACING_RIGHT, 1u));
    game_update_trundlers(&game);
    CHECK(w->trundlers.items[0].state == TRUNDLER_FLUNG);
    trundlers_clear(&w->trundlers);

    player->body.vel = (Vec2){ 0.0f, 200.0f };
    CHECK(player_stomp_rect(player, &stomp));
    CHECK(jumpers_add(&w->jumpers, (Vec2){ stomp.x + stomp.w / 2.0f, FLOOR_Y }, 1u));
    w->jumpers.items[0].state = JUMPER_HOLDING;
    w->jumpers.items[0].feet.y = stomp.y + stomp.h / 2.0f + JUMPER_BOX_HEIGHT + JUMPER_REACH_PX + JUMPER_HEAD_SIZE / 2.0f;
    game_update_jumpers(&game);
    CHECK(w->jumpers.items[0].state == JUMPER_KNOCKED && player->body.vel.y == -JUMPER_STOMP_BOUNCE);
    jumpers_clear(&w->jumpers);

    player->body.vel = (Vec2){ 0.0f, 200.0f };
    CHECK(chuggers_add(&w->chuggers, stomp.x - 2.0f, stomp.y + stomp.h + CHUGGER_HEIGHT - 4.0f, FACING_RIGHT, 1u));
    game_update_chuggers(&game);
    CHECK(w->chuggers.items[0].hits_left < CHUGGER_HITS && player->body.vel.y == -CHUGGER_BOUNCE);
    chuggers_clear(&w->chuggers);

    CHECK(rollers_add_chute(&w->rollers, (Vec2){ player->body.pos.x, 0.0f }, 1, 0.0f));
    CHECK(rollers_drop(&w->rollers, 0, 1u));
    w->rollers.items[0].body.pos = (Vec2){ player->body.pos.x + 2.0f, player->body.pos.y + 4.0f };
    game_update_rollers(&game);
    CHECK(w->rollers.items[0].popped > 0.0f);
    rollers_clear(&w->rollers);
    player->somersaulting = false;

    /* The boomerang and the fireball. */
    CHECK(trundlers_add(&w->trundlers, (Vec2){ 300.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    CHECK(jumpers_add(&w->jumpers, (Vec2){ 400.0f, FLOOR_Y }, 1u));
    w->jumpers.items[0].state = JUMPER_HOLDING;
    CHECK(chuggers_add(&w->chuggers, 500.0f, FLOOR_Y, FACING_RIGHT, 1u));
    CHECK(rollers_add_chute(&w->rollers, (Vec2){ 700.0f, 8.0f * TILE_SIZE }, 1, 0.0f));
    CHECK(rollers_drop(&w->rollers, 0, 1u));
    player->has_boomerang = true;
    player->boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { 300.0f, FLOOR_Y - 8.0f } };
    game_update_trundlers(&game);
    CHECK(w->trundlers.items[0].state == TRUNDLER_FLUNG);
    const Rect head = jumper_head_rect(&w->jumpers.items[0]);
    player->boomerang.pos = (Vec2){ head.x + 2.0f, head.y + 2.0f };
    game_update_jumpers(&game);
    CHECK(w->jumpers.items[0].state == JUMPER_KNOCKED);
    player->boomerang.pos = (Vec2){ w->chuggers.items[0].body.pos.x + 10.0f, w->chuggers.items[0].body.pos.y + 2.0f };
    game_update_chuggers(&game);
    CHECK(w->chuggers.items[0].hits_left < CHUGGER_HITS);
    player->boomerang.pos = (Vec2){ w->rollers.items[0].body.pos.x + 2.0f, w->rollers.items[0].body.pos.y + 2.0f };
    game_update_rollers(&game);
    CHECK(w->rollers.items[0].popped > 0.0f);
    player->boomerang.flying = false;

    trundlers_clear(&w->trundlers);
    jumpers_clear(&w->jumpers);
    chuggers_clear(&w->chuggers);
    rollers_clear(&w->rollers);
    CHECK(trundlers_add(&w->trundlers, (Vec2){ 300.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    CHECK(fireball_launch(&game.fireball, (Vec2){ 296.0f, FLOOR_Y - 12.0f }, 1));
    game_update_trundlers(&game);
    CHECK(w->trundlers.items[0].state == TRUNDLER_FLUNG && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    fireball_clear(&game.fireball);
    CHECK(jumpers_add(&w->jumpers, (Vec2){ 400.0f, FLOOR_Y }, 1u));
    w->jumpers.items[0].state = JUMPER_HOLDING;
    const Rect head2 = jumper_head_rect(&w->jumpers.items[0]);
    CHECK(fireball_launch(&game.fireball, (Vec2){ head2.x + 2.0f, head2.y + 2.0f }, 1));
    game_update_jumpers(&game);
    CHECK(w->jumpers.items[0].state == JUMPER_KNOCKED && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    fireball_clear(&game.fireball);
    CHECK(chuggers_add(&w->chuggers, 500.0f, FLOOR_Y, FACING_RIGHT, 1u));
    CHECK(fireball_launch(&game.fireball, (Vec2){ w->chuggers.items[0].body.pos.x + 10.0f, w->chuggers.items[0].body.pos.y + 2.0f }, 1));
    game_update_chuggers(&game);
    CHECK(w->chuggers.items[0].hits_left < CHUGGER_HITS && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    fireball_clear(&game.fireball);
    CHECK(rollers_add_chute(&w->rollers, (Vec2){ 700.0f, 8.0f * TILE_SIZE }, 1, 0.0f));
    CHECK(rollers_drop(&w->rollers, 0, 1u));
    CHECK(fireball_launch(&game.fireball, (Vec2){ w->rollers.items[0].body.pos.x + 1.0f, w->rollers.items[0].body.pos.y + 1.0f }, 1));
    game_update_rollers(&game);
    CHECK(w->rollers.items[0].popped > 0.0f && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    (void)me;
    game_free(&game);
}

static void test_the_icy_sword_freezes_the_workshop_creatures(void)
{
    Game game;
    workshop_game(&game);
    run_for(&game, 0u, 4);
    Workshop *w = &game.workshop;
    CHECK(trundlers_add(&w->trundlers, (Vec2){ 300.0f, FLOOR_Y }, FACING_RIGHT, 1u));
    CHECK(jumpers_add(&w->jumpers, (Vec2){ 400.0f, FLOOR_Y }, 1u));
    CHECK(chuggers_add(&w->chuggers, 500.0f, FLOOR_Y, FACING_RIGHT, 1u));
    CHECK(trundlers_freeze(&w->trundlers, trundler_rect(&w->trundlers.items[0])) == 1);
    CHECK(jumpers_freeze(&w->jumpers, jumper_crate_rect(&w->jumpers.items[0])) == 1);
    CHECK(chuggers_freeze(&w->chuggers, chugger_rect(&w->chuggers.items[0])) == 1);
    game_free(&game);
}

static void test_the_workshop_ends_at_a_pole_on_the_last_belt_and_the_music_goes_industrial_at_the_boiler_hall(void)
{
    Game game;
    workshop_game(&game);
    CHECK(game.has_goal);                                                            /* a stage with no boss ends at the pole, the workshop too */
    const int row = game.goal_row;
    CHECK(tilemap_get(&game.map, game.goal_col, row) == TILE_BELT);                  /* it stands on the last belt */
    game_place_player(&game, (Vec2){ game_goal_x(&game) - 40.0f, (float)(row * TILE_SIZE) }, FACING_RIGHT);
    game.single_stage = true;                                                        /* (as a stage is played: the goal finishes it) */
    run_for(&game, 0u, 3);
    CHECK(!game_stage_cleared(&game));
    run_for(&game, BUTTON_RIGHT, 120);                                               /* the belt carries him to it (and he walks on) */
    CHECK(game_stage_cleared(&game));
    game_free(&game);
    workshop_game(&game);
    const int boiler = game.workshop.layout.boiler_first;
    game.player.body.pos.x = (float)((boiler - WORKSHOP_BOILER_MUSIC_LEAD_COLS - 3) * TILE_SIZE);
    CHECK(!game_in_boiler(&game));
    game.player.body.pos.x = (float)((boiler - WORKSHOP_BOILER_MUSIC_LEAD_COLS + 1) * TILE_SIZE);
    CHECK(game_in_boiler(&game));
    game_free(&game);
}

static void test_the_yoyo_breaks_a_present_like_the_fist_the_cane_the_boomerang_and_the_fireball_do(void)
{
    Game game;
    workshop_game(&game);
    game_place_player(&game, (Vec2){ 400.0f, FLOOR_Y }, FACING_RIGHT);
    run_for(&game, 0u, 3);
    game.player.has_lantern = true;
    game.player.lantern_is_yoyo = true;
    const Vec2 hand = player_boomerang_hand(&game.player);
    const int row = (int)(hand.y / (float)TILE_SIZE);
    const int near_col = (int)((hand.x + 40.0f) / (float)TILE_SIZE);
    tilemap_set(&game.map, near_col, row, TILE_PRESENT);                              /* in reach of the throw */
    tilemap_set(&game.map, near_col + 12, row, TILE_PRESENT);                         /* far out of it */
    game.player.yoyo_throw = true;
    bool landed = false;
    for (int i = 0; i < 40; i++) {
        run_for(&game, 0u, 1);
        landed = landed || (game.yoyo.events & YOYO_EVENT_HIT) != 0;
    }
    CHECK(tilemap_get(&game.map, near_col, row) == TILE_EMPTY);                       /* broken */
    CHECK(tilemap_get(&game.map, near_col + 12, row) == TILE_PRESENT);                /* the rest is left alone */
    CHECK(landed);                                                                    /* and the blow was heard: the hit event for the sound and the sparks */
    game_free(&game);
}

void test_workshop_creatures(void)
{
    test_the_yoyo_breaks_a_present_like_the_fist_the_cane_the_boomerang_and_the_fireball_do();
    test_a_trundler_marches_about_its_home_and_turns_at_a_ledge_and_a_wall();
    test_a_trundler_turns_round_when_it_is_far_from_its_home();
    test_blows_fling_a_soldier_and_a_stomp_topples_it_and_both_end_it();
    test_a_frozen_soldier_stands_still_harmless_until_it_thaws_and_a_blow_breaks_the_ice();
    test_the_pose_of_a_soldier_rocks_with_its_march_and_is_thrown_back_when_flung();
    test_soldiers_are_placed_on_flat_floor_a_gap_apart_and_thicker_towards_the_end();
    test_a_jumper_sleeps_while_he_is_away_and_rattles_bursts_holds_and_closes_when_near();
    test_a_jumper_pose_shakes_when_rattling_and_flings_its_lid_when_open();
    test_only_the_head_of_an_open_jumper_can_be_struck_and_the_spring_shoves();
    test_a_frozen_jumper_stops_where_it_is_and_does_not_shove();
    test_jumpers_are_placed_on_flat_floor_and_thicker_towards_the_end();
    test_a_chugger_idles_whistles_charges_the_whole_track_and_comes_back();
    test_a_chugger_facing_left_begins_at_the_right_end_of_its_track();
    test_only_the_roof_counts_the_first_blow_stuns_and_the_second_ends_it();
    test_a_charging_chugger_is_harmful_all_over_and_an_idle_one_only_at_the_front();
    test_a_frozen_chugger_stops_and_a_blow_ends_the_ice();
    test_the_pose_of_a_chugger_puffs_shakes_and_turns_its_wheels();
    test_tracks_are_laid_on_plain_ground_only();
    test_a_yoyo_is_thrown_out_four_tiles_and_snaps_back_to_the_hand();
    test_a_yoyo_in_the_hand_follows_it_and_does_not_strike();
    test_holding_fire_after_the_throw_spins_it_round_him_and_letting_go_snaps_it_back();
    test_a_spinning_yoyo_winds_down_after_its_longest_time_and_a_left_throw_spins_the_other_way();
    test_the_workshop_rules_run_only_in_the_workshop();
    test_walking_into_a_soldier_a_toy_a_jet_a_plate_a_spring_or_a_locomotive_shoves_him();
    test_the_shove_rules_do_nothing_when_nothing_touches_him();
    test_a_belt_carries_him_a_soldier_and_a_toy_but_not_while_he_is_in_the_air();
    test_a_catwalk_carries_him_and_a_lift_raises_him_and_he_can_jump_up_through_it();
    test_the_yoyo_is_thrown_by_the_hand_it_is_in_and_cleared_when_not_held();
    test_a_thrown_yoyo_turns_a_valve_and_the_vents_of_its_group_shut();
    test_the_yoyo_strikes_every_workshop_creature_like_the_fist();
    test_every_other_striker_handles_every_workshop_creature();
    test_the_icy_sword_freezes_the_workshop_creatures();
    test_the_workshop_ends_at_a_pole_on_the_last_belt_and_the_music_goes_industrial_at_the_boiler_hall();
}
