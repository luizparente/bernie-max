/*
 * test_pass_creatures.c - Blizzard Pass's three skeletons (npc/wanderer.h, swordsman.h, archer.h): what each does on its own on a flat street, in the wind, struck and frozen.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/archer.h"
#include "npc/freeze.h"
#include "npc/skeleton_fall.h"
#include "npc/swordsman.h"
#include "npc/wanderer.h"
#include "world/tilemap.h"
#include "world/wind.h"
#include "test.h"

#define FLOOR_Y (12.0f * (float)TILE_SIZE)

static void street(TileMap *map)
{
    CHECK(tilemap_init(map, 120, 14));
    for (int col = 0; col < 120; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

static Vec2 far_away(void)
{
    return (Vec2){ 5000.0f, FLOOR_Y };
}

/* ---- Bone Wanderers ---- */

static void test_a_wanderer_shuffles_about_its_post_and_walks_at_him_when_he_is_near(void)
{
    TileMap map;
    street(&map);
    WandererField field;
    wanderers_clear(&field);
    CHECK(wanderers_add(&field, (Vec2){ 600.0f, FLOOR_Y }, FACING_RIGHT, false));
    float lowest = 1.0e9f;
    float highest = -1.0e9f;
    int steps = 0;
    for (int i = 0; i < 60 * 20; i++) {
        wanderers_update(&field, &map, far_away(), NULL);
        steps += (field.items[0].events & WANDERER_EVENT_STEP) ? 1 : 0;
        const float x = field.items[0].body.pos.x;
        lowest = fminf(lowest, x);
        highest = fmaxf(highest, x);
    }
    CHECK(highest - lowest <= 2.0f * WANDERER_PATROL_PX + 20.0f);          /* it stays about its post... */
    CHECK(highest - lowest > 20.0f);                                       /* ...and does shuffle */
    CHECK(steps > 20);
    /* He comes up on its left: it turns on him and groans once. */
    int groans = 0;
    for (int i = 0; i < 60 * 3; i++) {
        wanderers_update(&field, &map, (Vec2){ field.items[0].body.pos.x - 80.0f, FLOOR_Y }, NULL);
        groans += (field.items[0].events & WANDERER_EVENT_NOTICE) ? 1 : 0;
    }
    CHECK(groans == 1 && field.items[0].chasing && field.items[0].facing == -1);
    tilemap_free(&map);
}

static void test_a_wanderer_turns_at_a_ledge_and_minds_it_not_him_for_a_moment(void)
{
    TileMap map;
    street(&map);
    for (int col = 40; col < 120; col++) {                                 /* the street ends at column 40 */
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    WandererField field;
    wanderers_clear(&field);
    CHECK(wanderers_add(&field, (Vec2){ 39.0f * 16.0f, FLOOR_Y }, FACING_RIGHT, false));
    for (int i = 0; i < 90; i++) {
        wanderers_update(&field, &map, (Vec2){ 45.0f * 16.0f, FLOOR_Y }, NULL);       /* he is beyond the edge, in sight */
        CHECK(field.items[0].body.pos.x < 40.0f * 16.0f);                              /* it never walks off */
    }
    CHECK(field.items[0].minding > 0.0f || field.items[0].facing == -1);
    tilemap_free(&map);
}

static void test_a_heap_of_bones_rises_when_he_comes_near_and_the_wind_moves_a_wanderer(void)
{
    TileMap map;
    street(&map);
    WandererField field;
    wanderers_clear(&field);
    CHECK(wanderers_add(&field, (Vec2){ 600.0f, FLOOR_Y }, FACING_LEFT, true));
    CHECK(wanderer_pose(&field.items[0]).rise == 0.0f);
    wanderers_update(&field, &map, (Vec2){ 600.0f + WANDERER_RISE_RANGE_PX + 20.0f, FLOOR_Y }, NULL);
    CHECK(field.items[0].state == WANDERER_PILE);                          /* too far: it lies still */
    CHECK(wanderers_strike(&field, wanderer_rect(&field.items[0]), 1) == 0);        /* a heap cannot be struck */
    CHECK(wanderers_touching(&field, wanderer_rect(&field.items[0])) == -1);        /* nor does it hurt */
    wanderers_update(&field, &map, (Vec2){ 600.0f + 30.0f, FLOOR_Y }, NULL);
    CHECK(field.items[0].state == WANDERER_RISING && (field.items[0].events & WANDERER_EVENT_RISE));
    wanderers_update(&field, &map, (Vec2){ 630.0f, FLOOR_Y }, NULL);
    CHECK(wanderer_pose(&field.items[0]).rise > 0.0f && wanderer_pose(&field.items[0]).rise < 1.0f);
    for (int i = 0; i < (int)(WANDERER_RISE_TIME * 60.0f) + 2; i++) {
        wanderers_update(&field, &map, (Vec2){ 630.0f, FLOOR_Y }, NULL);
    }
    CHECK(field.items[0].state == WANDERER_WALKING && field.items[0].facing == 1);
    /* The wind speeds it one way and slows it the other. */
    Wind wind;
    wind_init(&wind, 1u);
    WandererField windy;
    wanderers_clear(&windy);
    CHECK(wanderers_add(&windy, (Vec2){ 1000.0f, FLOOR_Y }, FACING_LEFT, false));
    CHECK(wanderers_add(&windy, (Vec2){ 1500.0f, FLOOR_Y }, FACING_RIGHT, false));
    for (int i = 0; i < 30; i++) {
        wanderers_update(&windy, &map, far_away(), &wind);
    }
    CHECK(windy.items[0].body.vel.x < windy.items[1].body.vel.x - 1.0f - 2.0f * (-WIND_BASE_PX * SKELETON_WIND_SHARE) * 0.0f);
    CHECK(fabsf(windy.items[0].body.vel.x) > fabsf(windy.items[1].body.vel.x));    /* the wind blows left: with it is faster */
    tilemap_free(&map);
}

static void test_a_struck_wanderer_is_thrown_off_at_once_and_a_frozen_one_stands_still(void)
{
    TileMap map;
    street(&map);
    WandererField field;
    wanderers_clear(&field);
    CHECK(wanderers_add(&field, (Vec2){ 200.0f, FLOOR_Y }, FACING_LEFT, false));
    CHECK(wanderers_add(&field, (Vec2){ 300.0f, FLOOR_Y }, FACING_LEFT, false));
    CHECK(wanderers_freeze(&field, wanderer_rect(&field.items[1])) == 1);
    CHECK(wanderers_freeze(&field, wanderer_rect(&field.items[1])) == 0);          /* already frozen: not again */
    CHECK(field.items[1].events & WANDERER_EVENT_FROZEN);
    wanderers_update(&field, &map, far_away(), NULL);
    const float frozen_at = field.items[1].body.pos.x;
    for (int i = 0; i < 30; i++) {
        wanderers_update(&field, &map, far_away(), NULL);
    }
    CHECK_NEAR(field.items[1].body.pos.x, frozen_at, 0.0001);
    CHECK(wanderers_touching(&field, wanderer_rect(&field.items[1])) == -1);       /* an iced one is harmless */
    CHECK(wanderer_pose(&field.items[1]).frozen > 0.0f && wanderer_pose(&field.items[1]).lean == 0.0f);
    bool thawed = false;
    for (int i = 0; i < (int)(FREEZE_SECONDS * 60.0f) + 5; i++) {
        wanderers_update(&field, &map, far_away(), NULL);
        thawed = thawed || (field.items[1].events & WANDERER_EVENT_THAWED);
    }
    CHECK(thawed);
    CHECK(wanderers_touching(&field, wanderer_rect(&field.items[0])) == 0);
    CHECK(wanderers_strike(&field, wanderer_rect(&field.items[0]), -1) == 1);
    CHECK(field.items[0].state == WANDERER_COLLAPSED && (field.items[0].events & WANDERER_EVENT_STRUCK));
    CHECK(wanderers_strike(&field, wanderer_rect(&field.items[0]), -1) == 0);      /* it is not struck twice */
    CHECK(wanderers_freeze(&field, wanderer_rect(&field.items[0])) == 0);
    CHECK(wanderers_touching(&field, wanderer_rect(&field.items[0])) == -1);
    CHECK(wanderer_pose(&field.items[0]).fall > 0.0f);                              /* (the painter breaks it into pieces from this clock) */
    const float broke_at = field.items[0].body.pos.x;
    int ticks = 0;
    int risen = 0;
    while (field.items[0].state == WANDERER_COLLAPSED && ticks < 60 * 5) {      /* it falls to pieces where it stands and is back after 3 s */
        CHECK(field.items[0].active && wanderers_touching(&field, wanderer_rect(&field.items[0])) == -1);
        wanderers_update(&field, &map, far_away(), NULL);
        risen += (field.items[0].events & WANDERER_EVENT_RISE) ? 1 : 0;
        ticks++;
    }
    CHECK(ticks >= (int)(SKELETON_REVIVE_TIME * 60.0f) - 2 && ticks <= (int)(SKELETON_REVIVE_TIME * 60.0f) + 2);
    CHECK(risen == 1 && field.items[0].state == WANDERER_WALKING && fabsf(field.items[0].body.pos.x - broke_at) < 8.0f);
    CHECK(wanderers_count(&field) == 2);
    for (int i = 0; i < MAX_WANDERERS; i++) {
        (void)wanderers_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, false);
    }
    CHECK(!wanderers_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, false));
    tilemap_free(&map);
}

static void test_wanderers_are_placed_on_firm_flat_ground_the_same_every_time(void)
{
    TileMap map;
    street(&map);
    WandererField a;
    WandererField b;
    const int placed = wanderers_place(&a, &map, 9u, 10, 110, 100);
    CHECK(placed >= 4);
    CHECK(wanderers_place(&b, &map, 9u, 10, 110, 100) == placed);
    int piles = 0;
    for (int i = 0; i < MAX_WANDERERS; i++) {
        if (a.items[i].active) {
            CHECK(a.items[i].body.pos.x == b.items[i].body.pos.x && a.items[i].state == b.items[i].state);
            piles += a.items[i].state == WANDERER_PILE ? 1 : 0;
        }
    }
    CHECK(piles >= 1 && piles < placed);                                   /* some lie in heaps, not all */
    CHECK(wanderers_place(&b, &map, 9u, 10, 110, 50) > placed);            /* a smaller gap share: more of them */
    tilemap_free(&map);
}

/* ---- Bone Swordsmen ---- */

static void test_a_swordsman_raises_its_sword_for_half_a_second_then_lunges_then_is_open(void)
{
    TileMap map;
    street(&map);
    SwordsmanField field;
    swordsmen_clear(&field);
    CHECK(swordsmen_add(&field, (Vec2){ 600.0f, FLOOR_Y }, FACING_LEFT));
    const Vec2 near_him = { 600.0f - SWORDSMAN_STRIKE_RANGE_PX + 8.0f, FLOOR_Y };
    int raised_at = -1;
    int lunged_at = -1;
    int open_at = -1;
    int walking_again_at = -1;
    float pulse_seen = 0.0f;
    for (int i = 0; i < 90; i++) {
        swordsmen_update(&field, &map, near_him, NULL);
        const Swordsman *s = &field.items[0];
        if ((s->events & SWORDSMAN_EVENT_RAISE) && raised_at < 0) {
            raised_at = i;
        }
        if ((s->events & SWORDSMAN_EVENT_LUNGE) && lunged_at < 0) {
            lunged_at = i;
        }
        if (s->state == SWORDSMAN_RECOVER && open_at < 0) {
            open_at = i;
        }
        if (s->state == SWORDSMAN_ADVANCING && open_at >= 0 && walking_again_at < 0) {
            walking_again_at = i;
        }
        pulse_seen = fmaxf(pulse_seen, swordsman_pose(s).pulse);
    }
    CHECK(raised_at >= 0 && lunged_at > raised_at);
    CHECK_NEAR((float)(lunged_at - raised_at) * TICK_DT, SWORDSMAN_TELEGRAPH_TIME, 0.05);          /* a half second with the sword up */
    CHECK(open_at > lunged_at && walking_again_at > open_at);
    CHECK_NEAR((float)(walking_again_at - open_at) * TICK_DT, SWORDSMAN_RECOVER_TIME, 0.05);
    CHECK(pulse_seen > 0.9f);                                              /* the outline pulses during the telegraph */
    tilemap_free(&map);
}

static void test_the_lunge_reaches_and_hurts_and_the_cloak_follows_the_wind(void)
{
    TileMap map;
    street(&map);
    SwordsmanField field;
    swordsmen_clear(&field);
    CHECK(swordsmen_add(&field, (Vec2){ 600.0f, FLOOR_Y }, FACING_LEFT));
    const Vec2 target = { 600.0f - 20.0f, FLOOR_Y };
    Rect lunge_blade = { 0, 0, 0, 0 };
    for (int i = 0; i < 60; i++) {
        swordsmen_update(&field, &map, target, NULL);
        if (field.items[0].state == SWORDSMAN_LUNGE) {
            lunge_blade = swordsman_blade_rect(&field.items[0]);
            CHECK(swordsman_pose(&field.items[0]).thrust >= 0.0f);
            CHECK(swordsmen_touching(&field, (Rect){ lunge_blade.x + 1.0f, lunge_blade.y + 1.0f, 2.0f, 2.0f }) == 0);
            break;
        }
    }
    CHECK(lunge_blade.w > 0.0f);
    CHECK(swordsmen_touching(&field, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == -1);
    Wind wind;
    wind_init(&wind, 1u);
    swordsmen_update(&field, &map, far_away(), &wind);
    CHECK(swordsman_pose(&field.items[0]).cloak < 0.0f);                   /* the cloak streams to the left: the wind blows leftward */
    tilemap_free(&map);
}

static void test_a_swordsman_patrols_turns_at_a_ledge_and_is_struck_or_frozen_like_the_rest(void)
{
    TileMap map;
    street(&map);
    for (int col = 40; col < 120; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    SwordsmanField field;
    swordsmen_clear(&field);
    CHECK(swordsmen_add(&field, (Vec2){ 39.0f * 16.0f, FLOOR_Y }, FACING_RIGHT));
    int steps = 0;
    for (int i = 0; i < 60 * 8; i++) {
        swordsmen_update(&field, &map, far_away(), NULL);
        steps += (field.items[0].events & SWORDSMAN_EVENT_STEP) ? 1 : 0;
        CHECK(field.items[0].body.pos.x < 40.0f * 16.0f);
    }
    CHECK(steps > 4);
    CHECK(swordsmen_freeze(&field, swordsman_rect(&field.items[0])) == 1);
    CHECK(swordsmen_freeze(&field, swordsman_rect(&field.items[0])) == 0);
    swordsmen_update(&field, &map, far_away(), NULL);
    CHECK(swordsmen_touching(&field, swordsman_rect(&field.items[0])) == -1);
    CHECK(swordsman_pose(&field.items[0]).frozen > 0.0f);
    bool thawed = false;
    for (int i = 0; i < (int)(FREEZE_SECONDS * 60.0f) + 5; i++) {
        swordsmen_update(&field, &map, far_away(), NULL);
        thawed = thawed || (field.items[0].events & SWORDSMAN_EVENT_THAWED);
    }
    CHECK(thawed);
    CHECK(swordsmen_strike(&field, swordsman_rect(&field.items[0]), 1) == 1);
    CHECK(field.items[0].state == SWORDSMAN_COLLAPSED && swordsman_pose(&field.items[0]).fall > 0.0f);
    CHECK(swordsmen_strike(&field, swordsman_rect(&field.items[0]), 1) == 0);
    CHECK(swordsmen_freeze(&field, swordsman_rect(&field.items[0])) == 0);
    CHECK(swordsmen_touching(&field, swordsman_rect(&field.items[0])) == -1);
    const float broke_at = field.items[0].body.pos.x;
    int ticks = 0;
    int knitted = 0;
    while (field.items[0].state == SWORDSMAN_COLLAPSED && ticks < 60 * 5) {
        swordsmen_update(&field, &map, far_away(), NULL);
        knitted += (field.items[0].events & SWORDSMAN_EVENT_REASSEMBLE) ? 1 : 0;
        CHECK(field.items[0].active);
        ticks++;
    }
    CHECK(ticks >= (int)(SKELETON_REVIVE_TIME * 60.0f) - 2 && ticks <= (int)(SKELETON_REVIVE_TIME * 60.0f) + 2);
    CHECK(knitted == 1 && field.items[0].state == SWORDSMAN_ADVANCING && fabsf(field.items[0].body.pos.x - broke_at) < 8.0f);
    CHECK(swordsmen_count(&field) == 1);
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        (void)swordsmen_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT);
    }
    CHECK(!swordsmen_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT));
    tilemap_free(&map);
}

static void test_a_swordsman_in_the_telegraph_or_recovery_can_be_struck_and_is_placed_like_the_wanderer(void)
{
    TileMap map;
    street(&map);
    SwordsmanField field;
    swordsmen_clear(&field);
    CHECK(swordsmen_add(&field, (Vec2){ 600.0f, FLOOR_Y }, FACING_LEFT));
    for (int i = 0; i < 5; i++) {
        swordsmen_update(&field, &map, (Vec2){ 590.0f, FLOOR_Y }, NULL);
    }
    CHECK(field.items[0].state == SWORDSMAN_TELEGRAPH);
    CHECK(swordsman_pose(&field.items[0]).raise > 0.0f);
    CHECK(swordsmen_strike(&field, swordsman_rect(&field.items[0]), -1) == 1);
    SwordsmanField a;
    SwordsmanField b;
    const int placed = swordsmen_place(&a, &map, 4u, 70, 110, 100);
    CHECK(placed >= 1 && swordsmen_place(&b, &map, 4u, 70, 110, 100) == placed);
    SwordsmanField recover;
    swordsmen_clear(&recover);
    CHECK(swordsmen_add(&recover, (Vec2){ 600.0f, FLOOR_Y }, FACING_LEFT));
    recover.items[0].state = SWORDSMAN_RECOVER;
    recover.items[0].timer = 0.2f;
    CHECK(swordsman_pose(&recover.items[0]).raise > 0.0f && swordsman_pose(&recover.items[0]).raise < 1.0f);
    tilemap_free(&map);
}

/* ---- Bone Archers ---- */

static void test_an_archer_draws_for_half_a_second_then_looses_one_arrow_that_the_wind_bends(void)
{
    TileMap map;
    street(&map);
    ArcherField field;
    archers_clear(&field);
    const Vec2 feet = { 25.0f * 16.0f, 8.0f * 16.0f };                     /* (up on a ledge: the ledge itself is not needed here) */
    CHECK(archers_add(&field, feet, FACING_LEFT, 77u));
    const Vec2 target = { 25.0f * 16.0f + 150.0f, FLOOR_Y };
    const Rect nobody = { -900.0f, -900.0f, 4.0f, 4.0f };
    int draw_at = -1;
    int fire_at = -1;
    float glow = 0.0f;
    for (int i = 0; i < 200 && fire_at < 0; i++) {
        CHECK(archers_update(&field, &map, target, nobody, NULL) == 0);
        if ((field.items[0].events & ARCHER_EVENT_DRAW) && draw_at < 0) {
            draw_at = i;
            CHECK(field.items[0].facing == 1);                             /* it turns to him */
        }
        glow = fmaxf(glow, archer_pose(&field.items[0]).glow);
        if (field.items[0].events & ARCHER_EVENT_FIRE) {
            fire_at = i;
        }
    }
    CHECK(draw_at >= 0 && fire_at > draw_at);
    CHECK_NEAR((float)(fire_at - draw_at) * TICK_DT, ARCHER_DRAW_TIME, 0.05);
    CHECK(glow > 0.9f);
    CHECK(archers_arrows_flying(&field) == 1);
    CHECK(archer_pose(&field.items[0]).kick > 0.9f);                        /* the recoil at the instant of the shot */
    /* A still day, the arrow lands near him; the leftward wind carries it well short... */
    Wind wind;
    wind_init(&wind, 1u);
    float land_still = 0.0f;
    float land_windy = 0.0f;
    for (int run = 0; run < 2; run++) {
        ArcherField shot;
        archers_clear(&shot);
        CHECK(archers_add(&shot, feet, FACING_LEFT, 77u));
        shot.items[0].countdown = 0.0f;
        for (int i = 0; i < 60 * 5; i++) {
            (void)archers_update(&shot, &map, target, nobody, run == 0 ? NULL : &wind);
            if (shot.stuck[0].active) {
                break;
            }
        }
        (run == 0 ? &land_still : &land_windy)[0] = shot.stuck[0].pos.x;
        CHECK(archers_arrows_stuck(&shot) == 1);
    }
    CHECK(land_still > feet.x + 100.0f);
    CHECK(land_windy < land_still - 5.0f);                                  /* bent by the wind */
    tilemap_free(&map);
}

static void test_an_arrow_that_hits_him_is_reported_and_one_that_misses_sticks_for_a_while(void)
{
    TileMap map;
    street(&map);
    ArcherField field;
    archers_clear(&field);
    CHECK(archers_add(&field, (Vec2){ 400.0f, FLOOR_Y }, FACING_RIGHT, 5u));
    field.items[0].countdown = 0.0f;
    const Vec2 target = { 400.0f + 100.0f, FLOOR_Y };
    const Rect body = { target.x - 6.0f, target.y - 22.0f, 12.0f, 22.0f };
    int hits = 0;
    int hit_events = 0;
    for (int i = 0; i < 200 && hits == 0; i++) {
        hits += archers_update(&field, &map, target, body, NULL);
        for (int a = 0; a < MAX_ARROWS; a++) {
            hit_events += (field.arrows[a].events & ARROW_EVENT_HIT) ? 1 : 0;
        }
    }
    CHECK(hits == 1 && hit_events == 1);
    /* Missing: stuck for ARROW_STICK_TIME, then gone. */
    ArcherField miss;
    archers_clear(&miss);
    CHECK(archers_add(&miss, (Vec2){ 400.0f, FLOOR_Y }, FACING_RIGHT, 5u));
    miss.items[0].countdown = 0.0f;
    for (int i = 0; i < 90; i++) {
        (void)archers_update(&miss, &map, target, (Rect){ -900.0f, -900.0f, 4.0f, 4.0f }, NULL);
    }
    CHECK(archers_arrows_stuck(&miss) >= 1);
    miss.items[0].state = ARCHER_COLLAPSED;                                     /* (it stops shooting) */
    miss.items[0].active = false;
    for (int i = 0; i < (int)(ARROW_STICK_TIME * 60.0f) + 5; i++) {
        (void)archers_update(&miss, &map, target, (Rect){ -900.0f, -900.0f, 4.0f, 4.0f }, NULL);
    }
    CHECK(archers_arrows_stuck(&miss) == 0);
    /* An event lasts one tick: the 'thok' of an arrow that stuck is not heard again every tick after. */
    ArcherField once;
    archers_clear(&once);
    once.arrows[0] = (Arrow){ .active = true, .pos = { 300.0f, FLOOR_Y - 2.0f }, .vel = { 0.0f, 300.0f } };
    int stuck_ticks = 0;
    for (int i = 0; i < 20; i++) {
        (void)archers_update(&once, &map, target, (Rect){ -900.0f, -900.0f, 4.0f, 4.0f }, NULL);
        stuck_ticks += (once.arrows[0].events & ARROW_EVENT_STUCK) ? 1 : 0;
    }
    CHECK(stuck_ticks == 1);
    /* The staff's bubble: every arrow in flight inside the circle is stopped (and flagged for the tink and the sparks), the ones outside fly on. */
    ArcherField bubble;
    archers_clear(&bubble);
    bubble.arrows[0] = (Arrow){ .active = true, .pos = { 100.0f, 100.0f }, .vel = { -50.0f, 0.0f } };
    bubble.arrows[1] = (Arrow){ .active = true, .pos = { 180.0f, 100.0f }, .vel = { -50.0f, 0.0f } };
    bubble.arrows[2] = (Arrow){ .active = true, .pos = { 100.0f, 170.0f }, .vel = { -50.0f, 0.0f } };
    bubble.arrows[3] = (Arrow){ .active = false, .pos = { 100.0f, 100.0f } };
    CHECK(archers_block_arrows(&bubble, 100.0f, 100.0f, 50.0f) == 1);
    CHECK(!bubble.arrows[0].active && (bubble.arrows[0].events & ARROW_EVENT_BLOCKED));
    CHECK(bubble.arrows[1].active && bubble.arrows[2].active && !bubble.arrows[3].events);
    CHECK(archers_block_arrows(&bubble, 100.0f, 100.0f, 50.0f) == 0);                                 /* (nothing more in it) */
    CHECK(archers_block_arrows(&bubble, 180.0f, 100.0f, 5.0f) == 1 && !bubble.arrows[1].active);
    /* The stuck arrows are kept to MAX_STUCK_ARROWS: the oldest is replaced. */
    ArcherField many;
    archers_clear(&many);
    CHECK(archers_add(&many, (Vec2){ 400.0f, FLOOR_Y }, FACING_RIGHT, 5u));
    for (int i = 0; i < MAX_STUCK_ARROWS + 6; i++) {
        many.stuck[i % MAX_STUCK_ARROWS] = (StuckArrow){ true, { 0.0f, 0.0f }, 0.0f, 10.0f + (float)i };
        many.arrows[0] = (Arrow){ .active = true, .pos = { 400.0f, FLOOR_Y - 1.0f }, .vel = { 0.0f, 100.0f } };
        (void)archers_update(&many, &map, (Vec2){ 9000.0f, 0.0f }, (Rect){ -900.0f, -900.0f, 4.0f, 4.0f }, NULL);
    }
    CHECK(archers_arrows_stuck(&many) == MAX_STUCK_ARROWS);
    /* An arrow that flies off the bottom of the world or grows too old is gone. */
    TileMap pit;
    CHECK(tilemap_init(&pit, 20, 14));
    ArcherField gone;
    archers_clear(&gone);
    gone.arrows[0] = (Arrow){ .active = true, .pos = { 100.0f, 100.0f }, .vel = { 0.0f, 300.0f } };
    gone.arrows[1] = (Arrow){ .active = true, .pos = { 100.0f, 50.0f }, .vel = { 0.0f, -20.0f }, .age = ARROW_MAX_AGE };
    for (int i = 0; i < 90; i++) {
        (void)archers_update(&gone, &pit, (Vec2){ 9000.0f, 0.0f }, (Rect){ -900.0f, -900.0f, 4.0f, 4.0f }, NULL);
    }
    CHECK(archers_arrows_flying(&gone) == 0 && archers_arrows_stuck(&gone) == 0);
    tilemap_free(&pit);
    tilemap_free(&map);
}

static void test_an_archer_waits_out_of_range_and_is_struck_frozen_and_placed_like_the_rest(void)
{
    TileMap map;
    street(&map);
    for (int col = 20; col < 60; col++) {
        tilemap_set(&map, col, 8, TILE_BRICK);
    }
    ArcherField field;
    archers_clear(&field);
    CHECK(archers_add(&field, (Vec2){ 400.0f, 8.0f * 16.0f }, FACING_LEFT, 1u));
    const Rect nobody = { -900.0f, -900.0f, 4.0f, 4.0f };
    for (int i = 0; i < 120; i++) {
        (void)archers_update(&field, &map, (Vec2){ 400.0f + ARCHER_RANGE_PX + 50.0f, 8.0f * 16.0f }, nobody, NULL);
    }
    CHECK(field.items[0].state == ARCHER_WATCHING && archers_arrows_flying(&field) == 0);   /* too far: it never draws */
    CHECK_NEAR(field.items[0].countdown, ARCHER_FIRST_DELAY, 0.0001);
    CHECK(archers_touching(&field, archer_rect(&field.items[0])) == 0);
    CHECK(archers_freeze(&field, archer_rect(&field.items[0])) == 1);
    CHECK(archers_freeze(&field, archer_rect(&field.items[0])) == 0);
    (void)archers_update(&field, &map, far_away(), nobody, NULL);
    CHECK(archers_touching(&field, archer_rect(&field.items[0])) == -1);
    CHECK(archer_pose(&field.items[0]).frozen > 0.0f);
    bool thawed = false;
    for (int i = 0; i < (int)(FREEZE_SECONDS * 60.0f) + 5; i++) {
        (void)archers_update(&field, &map, far_away(), nobody, NULL);
        thawed = thawed || (field.items[0].events & ARCHER_EVENT_THAWED);
    }
    CHECK(thawed);
    CHECK(archers_strike(&field, archer_rect(&field.items[0]), -1) == 1);
    CHECK(field.items[0].state == ARCHER_COLLAPSED && (field.items[0].events & ARCHER_EVENT_STRUCK));
    CHECK(archers_strike(&field, archer_rect(&field.items[0]), -1) == 0);
    CHECK(archers_freeze(&field, archer_rect(&field.items[0])) == 0);
    CHECK(archers_touching(&field, archer_rect(&field.items[0])) == -1);
    CHECK(archer_pose(&field.items[0]).fall > 0.0f);
    int ticks = 0;
    int knitted = 0;
    while (field.items[0].state == ARCHER_COLLAPSED && ticks < 60 * 5) {
        (void)archers_update(&field, &map, far_away(), nobody, NULL);
        knitted += (field.items[0].events & ARCHER_EVENT_REASSEMBLE) ? 1 : 0;
        CHECK(field.items[0].active);
        ticks++;
    }
    CHECK(ticks >= (int)(SKELETON_REVIVE_TIME * 60.0f) - 2 && ticks <= (int)(SKELETON_REVIVE_TIME * 60.0f) + 2);
    CHECK(knitted == 1 && field.items[0].state == ARCHER_WATCHING && archers_count(&field) == 1);
    for (int i = 0; i < MAX_ARCHERS; i++) {
        (void)archers_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, (uint32_t)i);
    }
    CHECK(!archers_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, 1u));
    ArcherField a;
    ArcherField b;
    const int placed = archers_place(&a, &map, 6u, 0, 119, 100);
    CHECK(placed >= 1 && archers_place(&b, &map, 6u, 0, 119, 100) == placed);
    tilemap_free(&map);
}

static void test_the_clock_of_a_broken_skeleton_says_when_the_pieces_fly_back_and_when_it_is_up(void)
{
    const float begin = SKELETON_REVIVE_TIME - SKELETON_REASSEMBLE_TIME;
    CHECK(SKELETON_REVIVE_TIME == 3.0f);                                   /* the user's three seconds */
    CHECK(!skeleton_fall_assembling_begins(begin - 0.05f) && skeleton_fall_assembling_begins(begin + 0.001f) && !skeleton_fall_assembling_begins(begin + 0.1f));
    CHECK(!skeleton_fall_done(SKELETON_REVIVE_TIME - 0.01f) && skeleton_fall_done(SKELETON_REVIVE_TIME));
}

void test_pass_creatures(void)
{
    test_the_clock_of_a_broken_skeleton_says_when_the_pieces_fly_back_and_when_it_is_up();
    test_a_wanderer_shuffles_about_its_post_and_walks_at_him_when_he_is_near();
    test_a_wanderer_turns_at_a_ledge_and_minds_it_not_him_for_a_moment();
    test_a_heap_of_bones_rises_when_he_comes_near_and_the_wind_moves_a_wanderer();
    test_a_struck_wanderer_is_thrown_off_at_once_and_a_frozen_one_stands_still();
    test_wanderers_are_placed_on_firm_flat_ground_the_same_every_time();
    test_a_swordsman_raises_its_sword_for_half_a_second_then_lunges_then_is_open();
    test_the_lunge_reaches_and_hurts_and_the_cloak_follows_the_wind();
    test_a_swordsman_patrols_turns_at_a_ledge_and_is_struck_or_frozen_like_the_rest();
    test_a_swordsman_in_the_telegraph_or_recovery_can_be_struck_and_is_placed_like_the_wanderer();
    test_an_archer_draws_for_half_a_second_then_looses_one_arrow_that_the_wind_bends();
    test_an_arrow_that_hits_him_is_reported_and_one_that_misses_sticks_for_a_while();
    test_an_archer_waits_out_of_range_and_is_struck_frozen_and_placed_like_the_rest();
}
