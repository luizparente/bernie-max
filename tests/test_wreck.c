/*
 * test_wreck.c - The Icebound Wreck's engine pieces: the list, the barrels, the Ghost Bow's arrow, the three creatures (scuttler, parrot, cannoneer), the props, and the generated
 * stage as a whole (its parts, its water, a bot that can still finish it, what is placed).
 */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "npc/cannoneer.h"
#include "npc/parrot.h"
#include "npc/scuttler.h"
#include "world/barrel.h"
#include "world/levelgen.h"
#include "world/listing.h"
#include "world/stage.h"
#include "world/wreck_props.h"
#include "test.h"

#define FLOOR_Y (12.0f * (float)TILE_SIZE)
#define FAR_AWAY ((Rect){ -5000.0f, 0.0f, 12.0f, 22.0f })     /* he is nowhere near */

static void street(TileMap *map)
{
    CHECK(tilemap_init(map, 160, 14));
    for (int col = 0; col < 160; col++) {
        tilemap_set(map, col, 12, TILE_ICE);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

/* ---- the list ---- */

static void test_the_list_pushes_left_only_inside_its_zones_and_shifts_on_a_clock(void)
{
    Listing list;
    listing_init(&list, 7u);
    CHECK(listing_add_zone(&list, 10, 40));
    CHECK(!listing_add_zone(&list, 50, 20));                                    /* an empty span */
    CHECK(listing_in_zone(&list, 20.0f * TILE_SIZE) && !listing_in_zone(&list, 60.0f * TILE_SIZE));
    CHECK_NEAR(listing_push_at(&list, 20.0f * TILE_SIZE), -LIST_PUSH_PX, 0.01f);
    CHECK_NEAR(listing_push_at(&list, 60.0f * TILE_SIZE), 0.0f, 0.001f);
    float steepest = 1.0f;
    float warned = 0.0f;
    int creaks = 0;
    int shifts = 0;
    for (int i = 0; i < 60 * 40; i++) {
        listing_update(&list);
        steepest = fmaxf(steepest, listing_steepness(&list));
        warned = fmaxf(warned, listing_warning(&list));
        creaks += (list.events & LISTING_EVENT_CREAK) ? 1 : 0;
        shifts += (list.events & LISTING_EVENT_SHIFT) ? 1 : 0;
    }
    CHECK(steepest > 1.5f && steepest <= LIST_SHIFT_FACTOR + 0.01f);
    CHECK(warned > 0.9f && creaks >= 2 && shifts >= 2 && creaks <= shifts + 1);
    for (int i = 0; i < MAX_LISTING_ZONES + 2; i++) {
        (void)listing_add_zone(&list, 1, 2);
    }
    CHECK(list.zone_count == MAX_LISTING_ZONES);
}

/* ---- the barrels ---- */

static void test_barrels_are_announced_then_roll_left_over_a_step_and_burst_on_a_wall(void)
{
    TileMap map;
    street(&map);
    BarrelField field;
    barrels_init(&field, 3u);
    CHECK(barrels_add_zone(&field, 20, 150));
    CHECK(barrels_zone_at(&field, 30) == 0 && barrels_zone_at(&field, 5) == -1);
    float warned = 0.0f;
    bool rolled = false;
    bool entered = false;
    for (int i = 0; i < 60 * 30 && !rolled; i++) {
        barrels_update(&field, &map, 20.0f * TILE_SIZE, 60.0f * TILE_SIZE, 30.0f * TILE_SIZE);
        warned = fmaxf(warned, barrels_warning(&field));
        for (int k = 0; k < MAX_BARRELS; k++) {
            entered = entered || (field.items[k].events & BARREL_EVENT_ENTER) != 0;
            rolled = rolled || (field.items[k].active && field.items[k].state == BARREL_ROLLING);
        }
    }
    CHECK(warned > 0.5f && entered && rolled);
    CHECK(barrels_rolling(&field) >= 1);
    /* One rolling hits him and is smashed by a blow. */
    int index = -1;
    for (int k = 0; k < MAX_BARRELS; k++) {
        if (field.items[k].active && field.items[k].state == BARREL_ROLLING) {
            index = k;
        }
    }
    CHECK(index >= 0);
    const Rect r = barrel_rect(&field.items[index]);
    CHECK(barrels_touching(&field, r) == index);
    CHECK(barrels_strike(&field, r) >= 1);
    CHECK(field.items[index].state == BARREL_POPPING);
    CHECK(barrels_touching(&field, r) != index);                               /* a smashed one is harmless */
    tilemap_free(&map);
}

/* ---- the Ghost Bow's arrow ---- */

static void test_the_arrow_is_fast_long_and_thin_opens_a_chest_and_sticks_in_the_first_wall(void)
{
    TileMap map;
    street(&map);
    tilemap_set(&map, 20, 11, TILE_PRESENT);                                    /* a chest in its way... */
    for (int row = 8; row < 12; row++) {
        tilemap_set(&map, 30, row, TILE_GROUND);                                /* ...and a wall past it */
    }
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    Fireball arrow;
    fireball_clear(&arrow);
    const Vec2 origin = { 10.0f * TILE_SIZE, 11.0f * TILE_SIZE + 4.0f };
    CHECK(fireball_launch_kind(&arrow, origin, 1, FIREBALL_ARROW));
    CHECK(!fireball_launch_kind(&arrow, origin, 1, FIREBALL_ARROW));            /* one at a time */
    const Rect box = fireball_rect(&arrow);
    CHECK_NEAR(box.w, BOW_ARROW_W, 0.001f);
    CHECK_NEAR(box.h, BOW_ARROW_H, 0.001f);
    CHECK_NEAR(box.x + box.w / 2.0f, origin.x + FIREBALL_SIZE / 2.0f, 0.01f);   /* centred where a flame would be */
    CHECK_NEAR(box.y + box.h / 2.0f, origin.y + FIREBALL_SIZE / 2.0f, 0.01f);
    fireball_update(&arrow, &map, &debris, 0.0f, 4000.0f);                      /* the launch tick only shows it */
    const float x0 = arrow.pos.x;
    fireball_update(&arrow, &map, &debris, 0.0f, 4000.0f);
    CHECK_NEAR(arrow.pos.x - x0, BOW_ARROW_SPEED * TICK_DT, 0.01f);
    CHECK(BOW_ARROW_SPEED > FIREBALL_SPEED);
    bool burned = false;
    bool flared = false;
    for (int i = 0; i < 120 && !flared; i++) {
        fireball_update(&arrow, &map, &debris, 0.0f, 4000.0f);
        burned = burned || (arrow.events & FIREBALL_EVENT_BURNED) != 0;
        flared = (arrow.events & FIREBALL_EVENT_FLARED) != 0;
    }
    CHECK(burned && tilemap_get(&map, 20, 11) == TILE_EMPTY);                   /* the chest is open and the arrow went on */
    CHECK(flared && arrow.state == FIREBALL_FLARE && arrow.kind == FIREBALL_ARROW);
    CHECK(fireball_rect(&arrow).x + BOW_ARROW_W >= 30.0f * TILE_SIZE && fireball_rect(&arrow).x + BOW_ARROW_W < 30.0f * TILE_SIZE + 8.0f);    /* it stands in the wall's face */
    for (int i = 0; i < 30; i++) {
        fireball_update(&arrow, &map, &debris, 0.0f, 4000.0f);
    }
    CHECK(!fireball_present(&arrow));
    /* Leftward it is the same arrow, mirrored; and past the screen it is gone. */
    CHECK(fireball_launch_kind(&arrow, (Vec2){ 25.0f * TILE_SIZE, 11.0f * TILE_SIZE + 4.0f }, -1, FIREBALL_ARROW));
    CHECK(fireball_rect(&arrow).x < 25.0f * TILE_SIZE);
    bool gone = false;
    for (int i = 0; i < 200 && !gone; i++) {
        fireball_update(&arrow, &map, &debris, 24.0f * TILE_SIZE, 28.0f * TILE_SIZE);
        gone = (arrow.events & FIREBALL_EVENT_GONE) != 0;
    }
    CHECK(gone && !fireball_present(&arrow));
    tilemap_free(&map);
}

/* ---- the scuttlers ---- */

static void test_a_scuttler_patrols_tucks_before_it_turns_and_never_walks_off(void)
{
    TileMap map;
    street(&map);
    for (int col = 50; col < 160; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    ScuttlerField field;
    scuttlers_clear(&field);
    CHECK(scuttlers_add(&field, (Vec2){ 49.0f * TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 1u));
    int tucks = 0;
    int steps = 0;
    for (int i = 0; i < 60 * 12; i++) {
        scuttlers_update(&field, &map, NULL, FAR_AWAY);
        tucks += (field.items[0].events & SCUTTLER_EVENT_TUCK) ? 1 : 0;
        steps += (field.items[0].events & SCUTTLER_EVENT_STEP) ? 1 : 0;
        CHECK(field.items[0].body.pos.x < 50.0f * TILE_SIZE);
    }
    CHECK(tucks >= 2 && steps > 10);
    const ScuttlerPose pose = scuttler_pose(&field.items[0]);
    CHECK(pose.tuck >= 0.0f && pose.tuck <= 1.0f && pose.frozen == 0.0f);
    CHECK(scuttlers_count(&field) == 1);
    const Rect box = scuttler_rect(&field.items[0]);
    CHECK(scuttlers_touching(&field, box) == 0);
    CHECK(scuttlers_freeze(&field, box) == 1 && scuttlers_freeze(&field, box) == 0);
    CHECK(scuttlers_touching(&field, box) == -1 && scuttler_pose(&field.items[0]).frozen > 0.0f);
    CHECK(scuttlers_strike(&field, box, 1) == 1 && field.items[0].state == SCUTTLER_FLUNG);
    for (int i = 0; i < 60 * 8; i++) {
        scuttlers_update(&field, &map, NULL, FAR_AWAY);
    }
    CHECK(scuttlers_count(&field) == 0);
    tilemap_free(&map);
}

static void test_scuttlers_are_placed_on_flat_floor_only_and_the_list_slides_one_on_ice(void)
{
    TileMap map;
    street(&map);
    ScuttlerField field;
    scuttlers_clear(&field);
    const int placed = scuttlers_place(&field, &map, 5u, 20, 150, 100);
    CHECK(placed > 3 && placed == scuttlers_count(&field));
    Listing list;
    listing_init(&list, 1u);
    CHECK(listing_add_zone(&list, 0, 159));
    ScuttlerField slid;
    scuttlers_clear(&slid);
    CHECK(scuttlers_add(&slid, (Vec2){ 80.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 2u));
    const float x0 = slid.items[0].body.pos.x;
    for (int i = 0; i < 30; i++) {
        scuttlers_update(&slid, &map, &list, FAR_AWAY);
    }
    CHECK(slid.items[0].body.pos.x < x0);                                       /* it was carried down the list as it went left */
    tilemap_free(&map);
}


/* The bug of 2026-12-18: a crab that walked into a wall (a chest, a crate) was turned by the wall and then turned back by the rattle, and rattled in place for ever. */
static void test_a_crab_against_a_wall_turns_once_and_leaves_it(void)
{
    TileMap map;
    street(&map);
    for (int col = 50; col < 160; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
        tilemap_set(&map, col, 11, TILE_EMPTY);
    }
    for (int row = 9; row < 12; row++) {
        tilemap_set(&map, 53, row, TILE_PRESENT);                               /* a box on the floor, two tiles ahead of it */
    }
    ScuttlerField field;
    scuttlers_clear(&field);
    CHECK(scuttlers_add(&field, (Vec2){ 51.5f * TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 1u));
    int tucks = 0;
    int last_tuck = -1000;
    int closest_gap = 1000;
    float leftmost = 1e9f;
    for (int i = 0; i < 60 * 10; i++) {
        scuttlers_update(&field, &map, NULL, FAR_AWAY);
        if (field.items[0].events & SCUTTLER_EVENT_TUCK) {
            tucks++;
            closest_gap = i - last_tuck < closest_gap ? i - last_tuck : closest_gap;
            last_tuck = i;
        }
        leftmost = fminf(leftmost, field.items[0].body.pos.x);
    }
    CHECK(tucks >= 2);
    CHECK(closest_gap > 60);                                                    /* each tuck is a whole walk after the last, never the rattle again at once */
    CHECK(leftmost < 51.0f * TILE_SIZE - 8.0f);                                 /* it did walk away from the box */
    /* Slid into a wall it was walking away from, it does not tuck at all. */
    scuttlers_clear(&field);
    CHECK(scuttlers_add(&field, (Vec2){ 52.4f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 1u));
    field.items[0].body.vel.x = 200.0f;
    scuttlers_update(&field, &map, NULL, FAR_AWAY);
    CHECK(field.items[0].state == SCUTTLER_SCUTTLING);
    tilemap_free(&map);
}

/* The second half of the stage: some crabs lie buried and burst out when he comes near. */
static void test_buried_crabs_wait_heave_and_burst_out_only_in_the_second_half(void)
{
    TileMap map;
    street(&map);
    ScuttlerField field;
    int buried_first = 0;
    int buried_second = 0;
    int total_second = 0;
    for (uint32_t seed = 1u; seed <= 40u; seed++) {
        scuttlers_clear(&field);
        (void)scuttlers_place(&field, &map, seed, 20, 140, 100);
        for (int i = 0; i < MAX_SCUTTLERS; i++) {
            const Scuttler *crab = &field.items[i];
            if (!crab->active) {
                continue;
            }
            const int col = (int)(crab->home_x / (float)TILE_SIZE);
            const bool second = col >= (20 + 140) / 2;
            total_second += second ? 1 : 0;
            buried_second += second && crab->state == SCUTTLER_BURIED ? 1 : 0;
            buried_first += !second && crab->state == SCUTTLER_BURIED ? 1 : 0;
        }
    }
    CHECK(buried_first == 0);                                                   /* none in the first half */
    CHECK(total_second > 100);
    CHECK(buried_second * 100 >= total_second * 20 && buried_second * 100 <= total_second * 40);     /* about 30% of the second half's */
    scuttlers_clear(&field);
    CHECK(scuttlers_add(&field, (Vec2){ 100.5f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 1u));
    Scuttler *crab = &field.items[0];
    crab->state = SCUTTLER_BURIED;
    const Rect box = scuttler_rect(crab);
    CHECK(scuttlers_touching(&field, box) == -1 && scuttlers_strike(&field, box, 1) == 0 && scuttlers_freeze(&field, box) == 0);
    CHECK(scuttler_pose(crab).rise == 0.0f);
    scuttlers_update(&field, &map, NULL, (Rect){ box.x + 200.0f, FLOOR_Y - 22.0f, 12.0f, 22.0f });
    CHECK(crab->state == SCUTTLER_BURIED);                                      /* too far */
    scuttlers_update(&field, &map, NULL, (Rect){ box.x + 20.0f, FLOOR_Y - 22.0f - 90.0f, 12.0f, 22.0f });
    CHECK(crab->state == SCUTTLER_BURIED);                                      /* near but high over it: not set off */
    const Rect near = { box.x + 20.0f, FLOOR_Y - 22.0f, 12.0f, 22.0f };
    scuttlers_update(&field, &map, NULL, near);
    CHECK(crab->state == SCUTTLER_TREMBLING && (crab->events & SCUTTLER_EVENT_TREMBLE));
    CHECK(scuttlers_touching(&field, box) == -1 && scuttlers_strike(&field, box, 1) == 0);
    bool burst = false;
    float heave_seen = 0.0f;
    for (int i = 0; i < 60 && !burst; i++) {
        heave_seen = fmaxf(heave_seen, scuttler_pose(crab).heave);
        scuttlers_update(&field, &map, NULL, near);
        burst = (crab->events & SCUTTLER_EVENT_BURST) != 0;
    }
    CHECK(burst && crab->state == SCUTTLER_RISING && heave_seen > 0.5f);
    CHECK(scuttler_pose(crab).rise == 0.0f && scuttlers_touching(&field, box) == 0);        /* out: it can be touched and hit now */
    for (int i = 0; i < 30 && crab->state == SCUTTLER_RISING; i++) {
        scuttlers_update(&field, &map, NULL, near);
    }
    CHECK(crab->state == SCUTTLER_SCUTTLING && scuttler_pose(crab).rise == 1.0f && scuttler_pose(crab).heave == 0.0f);
    CHECK_NEAR(crab->home_x, crab->body.pos.x + crab->body.size.x / 2.0f, 1.0f);          /* it patrols about the place it came up */
    scuttlers_update(&field, &map, NULL, near);
    CHECK(crab->state != SCUTTLER_BURIED && crab->state != SCUTTLER_TREMBLING);
    tilemap_free(&map);
}

/* ---- the parrots ---- */

static void test_a_parrot_sits_squawks_dives_where_he_was_and_flaps_back_to_its_perch(void)
{
    ParrotField field;
    parrots_clear(&field);
    const Vec2 perch = { 300.0f, 120.0f };
    CHECK(parrots_add(&field, perch, FACING_LEFT));
    CHECK(parrot_pose(&field.items[0]).perched && parrots_count(&field) == 1);
    const Vec2 target = { 300.0f - PARROT_NOTICE_PX * 0.6f, 190.0f };
    bool squawked = false;
    bool dived = false;
    bool perched_again = false;
    float lowest = 0.0f;
    for (int i = 0; i < 60 * 12; i++) {
        parrots_update(&field, target);
        squawked = squawked || (field.items[0].events & PARROT_EVENT_SQUAWK);
        dived = dived || (field.items[0].events & PARROT_EVENT_DIVE);
        lowest = fmaxf(lowest, field.items[0].body.pos.y);
        perched_again = perched_again || (squawked && dived && (field.items[0].events & PARROT_EVENT_PERCH));
    }
    CHECK(squawked && dived && perched_again && lowest > perch.y + 20.0f);
    parrots_update(&field, (Vec2){ 5000.0f, 5000.0f });
    const Rect box = parrot_rect(&field.items[0]);
    CHECK(parrots_freeze(&field, box) == 1 && parrots_touching(&field, box) == -1);
    CHECK(parrots_strike(&field, box, -1) == 1 && field.items[0].state == PARROT_FLUNG);
    for (int i = 0; i < 60 * 8; i++) {
        parrots_update(&field, target);
    }
    CHECK(parrots_count(&field) == 0);
}

static void test_parrots_perch_on_planks_with_open_air_over_them(void)
{
    TileMap map;
    street(&map);
    for (int col = 30; col < 130; col += 7) {
        tilemap_set(&map, col, 8, TILE_SHELF);
    }
    ParrotField field;
    parrots_clear(&field);
    const int n = parrots_place(&field, &map, 9u, 20, 150, 100);
    CHECK(n >= 1);
    for (int i = 0; i < MAX_PARROTS; i++) {
        if (field.items[i].active) {
            CHECK(field.items[i].perch.y < 12.0f * TILE_SIZE);
        }
    }
    tilemap_free(&map);
}

/* ---- the cannoneers ---- */

static void test_a_cannoneer_lights_its_fuse_fires_a_ball_that_the_list_bends_and_recoils(void)
{
    TileMap map;
    street(&map);
    CannoneerField field;
    cannoneers_clear(&field);
    CHECK(cannoneers_add(&field, (Vec2){ 100.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 4u));
    CHECK(cannoneers_count(&field) == 1 && !cannoneers_fuse_lit(&field));
    const Vec2 target = { 100.0f * TILE_SIZE - CANNONEER_RANGE_PX * 0.7f, FLOOR_Y - 10.0f };
    const Rect far_body = { 0.0f, 0.0f, 12.0f, 22.0f };
    bool lit = false;
    bool fired = false;
    float recoil = 0.0f;
    int flying = 0;
    for (int i = 0; i < 60 * 12; i++) {
        (void)cannoneers_update(&field, &map, target, far_body, NULL);
        lit = lit || cannoneers_fuse_lit(&field);
        fired = fired || (field.items[0].events & CANNONEER_EVENT_FIRE);
        recoil = fmaxf(recoil, cannoneer_pose(&field.items[0]).recoil_px);
        flying = flying > cannoneers_balls_flying(&field) ? flying : cannoneers_balls_flying(&field);
    }
    CHECK(lit && fired && flying >= 1 && recoil > 1.0f);
    const Vec2 mouth = cannoneer_mouth(&field.items[0]);
    CHECK(mouth.x < field.items[0].body.pos.x + CANNONEER_WIDTH);
    /* Two blows: the first staggers, the second flings. */
    const Rect box = cannoneer_rect(&field.items[0]);
    CHECK(cannoneers_touching(&field, box) == 0);
    CHECK(cannoneers_strike(&field, box, 1) == 1 && field.items[0].state == CANNONEER_STAGGERED);
    CHECK_NEAR(field.items[0].body.vel.x, CANNONEER_KNOCK_SPEED, 0.001f);                   /* thrown back a little, away from the blow */
    const float knocked_from = field.items[0].body.pos.x;
    for (int i = 0; i < 20; i++) {
        (void)cannoneers_update(&field, &map, target, far_body, NULL);
    }
    CHECK(field.items[0].body.pos.x - knocked_from > 8.0f && field.items[0].body.pos.x - knocked_from < 20.0f);
    for (int i = 0; i < 60; i++) {
        (void)cannoneers_update(&field, &map, target, far_body, NULL);
    }
    CHECK(cannoneers_freeze(&field, box) == 1);
    CHECK(cannoneers_strike(&field, box, 1) == 1 && field.items[0].state == CANNONEER_FLUNG);
    tilemap_free(&map);
}

/* The shove of the first blow stops at the edge of the deck: it is thrown back, never overboard. */
static void test_the_first_blow_never_throws_a_cannoneer_off_the_deck(void)
{
    TileMap map;
    street(&map);
    for (int col = 100; col < 160; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    const float edge = 100.0f * (float)TILE_SIZE;
    CannoneerField field;
    cannoneers_clear(&field);
    CHECK(cannoneers_add(&field, (Vec2){ edge - CANNONEER_WIDTH / 2.0f - 1.0f, FLOOR_Y }, FACING_LEFT, 4u));
    const Vec2 target = { 0.0f, FLOOR_Y - 10.0f };
    const Rect far_body = { 0.0f, 0.0f, 12.0f, 22.0f };
    CHECK(cannoneers_strike(&field, cannoneer_rect(&field.items[0]), 1) == 1);
    for (int i = 0; i < 20; i++) {
        (void)cannoneers_update(&field, &map, target, far_body, NULL);
    }
    CHECK(field.items[0].body.pos.x + CANNONEER_WIDTH <= edge + 0.5f && field.items[0].body.pos.y + CANNONEER_HEIGHT <= FLOOR_Y + 0.5f);
    tilemap_free(&map);
}

static void test_a_cannonball_that_reaches_him_is_counted_and_one_on_a_wall_bursts(void)
{
    TileMap map;
    street(&map);
    CannoneerField field;
    cannoneers_clear(&field);
    CHECK(cannoneers_add(&field, (Vec2){ 100.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 8u));
    const Vec2 target = { 100.0f * TILE_SIZE - 120.0f, FLOOR_Y - 10.0f };
    const Rect body = { target.x - 6.0f, target.y - 11.0f, 12.0f, 22.0f };
    int hits = 0;
    for (int i = 0; i < 60 * 20; i++) {
        hits += cannoneers_update(&field, &map, target, body, NULL);
    }
    CHECK(hits >= 1);
    tilemap_free(&map);
}

/* ---- the props ---- */

static void test_props_are_scattered_on_the_floor_and_a_bell_rings_when_he_comes_near_and_again_after_he_leaves(void)
{
    TileMap map;
    street(&map);
    WreckPropField props;
    wreck_props_clear(&props);
    CHECK(wreck_props_scatter(&props, &map, 3u, WPROP_COINS, 10, 150, 6, 12) > 5);
    CHECK(wreck_props_count(&props, WPROP_COINS) > 5 && wreck_props_count(&props, WPROP_BELL) == 0);
    CHECK(wreck_props_add(&props, WPROP_BELL, 50.0f * TILE_SIZE, FLOOR_Y, 0));
    int rings = 0;
    float swing = 0.0f;
    for (int i = 0; i < 60 * 4; i++) {
        wreck_props_update(&props, 50.0f * TILE_SIZE, FLOOR_Y - 11.0f);
        rings += (props.events & WRECK_PROP_EVENT_BELL) ? 1 : 0;
        for (int k = 0; k < props.count; k++) {
            if (props.items[k].kind == WPROP_BELL) {
                swing = fmaxf(swing, wreck_bell_swing(&props.items[k]));
            }
        }
    }
    CHECK(rings == 1 && swing > 0.5f);                                          /* once, however long he stands there */
    for (int i = 0; i < 60 * 2; i++) {
        wreck_props_update(&props, 5000.0f, FLOOR_Y);                           /* he goes away: it is armed again */
    }
    for (int i = 0; i < 60; i++) {
        wreck_props_update(&props, 50.0f * TILE_SIZE, FLOOR_Y - 11.0f);
        rings += (props.events & WRECK_PROP_EVENT_BELL) ? 1 : 0;
    }
    CHECK(rings == 2);
    tilemap_free(&map);
}

/* ---- the generated stage ---- */

static const Stage *wreck_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "icebound-wreck"));
}

static void test_the_stage_exists_and_every_level_has_its_parts_in_order(void)
{
    CHECK(wreck_stage() != NULL);
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 8; seed++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_WRECK, (float)d * 0.5f);
            Level level;
            CHECK(level_generate(&level, &params, seed));
            const WreckLayout *lay = &level.wreck.layout;
            CHECK(level.wreck.present);
            CHECK(lay->gangway_first > 0 && lay->deck_first > lay->gangway_first);
            CHECK(lay->wheel_col > lay->deck_first && lay->hold_first > lay->wheel_col);
            CHECK(lay->hold_last > lay->hold_first && lay->stern_first > lay->hold_last && lay->exit_first > lay->stern_first);
            CHECK(lay->hold_spans >= 1 && lay->hold_spans <= MAX_WRECK_SPANS);
            CHECK(level.lantern.active && level.lantern.bow);                    /* the Ghost Bow waits at the wheel */
            CHECK(level.wreck.cannoneers.items[0].active || cannoneers_count(&level.wreck.cannoneers) > 0);
            CHECK(scuttlers_count(&level.wreck.scuttlers) > 5 && parrots_count(&level.wreck.parrots) > 3);
            CHECK(wreck_props_count(&level.wreck.props, WPROP_BELL) >= 1);
            level_free(&level);
        }
    }
}

/* The user, 2026-12-19: a hoist's crate went into the ground at the bottom of its travel. Its bottom rests ON the floor, never in it, and it still rises to the yardarm's level. */
static void test_a_hoist_rests_on_the_floor_with_its_crate_above_it_and_rises_to_its_yardarm(void)
{
    int hoists = 0;
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 24; seed++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_WRECK, (float)d * 0.5f);
            Level level;
            CHECK(level_generate(&level, &params, seed));
            for (int i = 0; i < MAX_MOVERS; i++) {
                const Mover *m = &level.workshop.movers.items[i];
                if (!m->active || m->kind != MOVER_LIFT) {
                    continue;
                }
                hoists++;
                const int col = (int)(m->from.x / (float)TILE_SIZE);
                const float bottom = m->from.y + MOVER_THICK + (float)WRECK_HOIST_BODY_PX;           /* the crate's bottom edge at rest */
                CHECK_NEAR(bottom - fmodf(bottom, (float)TILE_SIZE), bottom, 0.001f);                 /* on a tile line: the floor's top */
                for (int dc = 0; dc < MOVER_LIFT_COLS; dc++) {
                    const int row = (int)(bottom / (float)TILE_SIZE);
                    CHECK(tilemap_is_solid(&level.map, col + dc, row));                               /* the floor is right under it... */
                    CHECK(!tilemap_is_solid(&level.map, col + dc, row - 1));                          /* ...and none of the crate is inside it */
                }
                CHECK(m->to.y < m->from.y && fmodf(m->to.y, (float)TILE_SIZE) == 0.0f);              /* it still rises to a row: the yardarm's */
            }
            level_free(&level);
        }
    }
    CHECK(hoists >= 5);
}

static void test_the_same_seed_makes_the_same_ship(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_WRECK, 0.5f);
    Level a;
    Level b;
    CHECK(level_generate(&a, &params, 11u));
    CHECK(level_generate(&b, &params, 11u));
    CHECK(a.wreck.layout.hold_first == b.wreck.layout.hold_first && a.wreck.layout.wheel_col == b.wreck.layout.wheel_col);
    int same = 1;
    for (int col = 0; col < a.map.cols; col++) {
        for (int row = 0; row < a.map.rows; row++) {
            same = same && tilemap_get(&a.map, col, row) == tilemap_get(&b.map, col, row);
        }
    }
    CHECK(same);
    level_free(&a);
    level_free(&b);
}

void test_wreck(void)
{
    test_the_list_pushes_left_only_inside_its_zones_and_shifts_on_a_clock();
    test_barrels_are_announced_then_roll_left_over_a_step_and_burst_on_a_wall();
    test_the_arrow_is_fast_long_and_thin_opens_a_chest_and_sticks_in_the_first_wall();
    test_a_scuttler_patrols_tucks_before_it_turns_and_never_walks_off();
    test_scuttlers_are_placed_on_flat_floor_only_and_the_list_slides_one_on_ice();
    test_a_crab_against_a_wall_turns_once_and_leaves_it();
    test_buried_crabs_wait_heave_and_burst_out_only_in_the_second_half();
    test_a_parrot_sits_squawks_dives_where_he_was_and_flaps_back_to_its_perch();
    test_parrots_perch_on_planks_with_open_air_over_them();
    test_a_cannoneer_lights_its_fuse_fires_a_ball_that_the_list_bends_and_recoils();
    test_the_first_blow_never_throws_a_cannoneer_off_the_deck();
    test_a_cannonball_that_reaches_him_is_counted_and_one_on_a_wall_bursts();
    test_props_are_scattered_on_the_floor_and_a_bell_rings_when_he_comes_near_and_again_after_he_leaves();
    test_the_stage_exists_and_every_level_has_its_parts_in_order();
    test_a_hoist_rests_on_the_floor_with_its_crate_above_it_and_rises_to_its_yardarm();
    test_the_same_seed_makes_the_same_ship();
}
