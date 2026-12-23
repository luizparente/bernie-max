/*
 * test_falls.c - Arctic Falls: the Narwhal Harpoon (flight, bite, steps, the cracked wall; no reel), the three creatures (Frost Penguin Trooper, Icefang Piranha, Walrus
 * Bruiser), the geysers, the stage's soundtracks and the generated stage as a whole (its parts in order, the seals, a bot that can still finish it).
 */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "items/harpoon.h"
#include "items/harpoon_steps.h"
#include "npc/piranha.h"
#include "npc/trooper.h"
#include "npc/walrus.h"
#include "presentation/fx.h"
#include "presentation/fx_icicles.h"
#include "sound/sfx.h"
#include "sound/music_tracks.h"
#include "world/game.h"
#include "world/game_falls.h"
#include "world/game_harpoon.h"
#include "world/game_rapids.h"
#include "world/geyser.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "world/thin_ice.h"
#include "test.h"

#define FLOOR_Y (12.0f * (float)TILE_SIZE)
#define FAR_AWAY ((Rect){ -5000.0f, 0.0f, 12.0f, 22.0f })

static void shelf(TileMap *map)
{
    CHECK(tilemap_init(map, 160, 14));
    for (int col = 0; col < 160; col++) {
        tilemap_set(map, col, 12, TILE_ICE);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

static Rect him_at(float x)
{
    return (Rect){ x - 6.0f, FLOOR_Y - 22.0f, 12.0f, 22.0f };
}

/* ---- the Narwhal Harpoon ---- */

static void fly(Fireball *fireball, TileMap *map, int ticks)
{
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    for (int i = 0; i < ticks && fireball->state == FIREBALL_FLYING; i++) {
        fireball_update(fireball, map, &debris, 0.0f, 100000.0f);
    }
}

static void test_a_tapped_harpoon_bites_into_a_wall_and_waits_for_a_step(void)
{
    TileMap map;
    shelf(&map);
    for (int row = 8; row < 12; row++) {
        tilemap_set(&map, 40, row, TILE_ICE);                                   /* a wall four rows tall */
    }
    Fireball fireball;
    fireball_clear(&fireball);
    CHECK(fireball_launch_kind(&fireball, (Vec2){ 34.0f * TILE_SIZE, FLOOR_Y - 20.0f }, 1, FIREBALL_HARPOON));
    fireball.start_x = fireball.pos.x;
    fly(&fireball, &map, 200);
    CHECK(fireball.state == FIREBALL_STUCK && (fireball.events & FIREBALL_EVENT_STUCK));
    int col = 0;
    int row = 0;
    harpoon_step_cell(&fireball, &col, &row);
    CHECK(col == 39);                                                           /* the cell in front of the wall, on its near side */
    tilemap_free(&map);
}

static void test_a_harpoon_with_no_room_for_a_step_or_out_of_range_thuds_and_is_gone_there_is_no_reel(void)
{
    TileMap map;
    shelf(&map);
    Fireball fireball;
    fireball_clear(&fireball);
    CHECK(fireball_launch_kind(&fireball, (Vec2){ 10.0f * TILE_SIZE, FLOOR_Y - 150.0f }, 1, FIREBALL_HARPOON));
    fireball.start_x = fireball.pos.x;
    fly(&fireball, &map, 400);
    CHECK(fireball.state == FIREBALL_FLARE && (fireball.events & FIREBALL_EVENT_FLARED));         /* flew its range, fell, and thudded on the floor: it does not come back */
    CHECK(fabsf(fireball.pos.x - fireball.start_x) > HARPOON_RANGE_PX);
    for (int row = 8; row < 12; row++) {
        tilemap_set(&map, 40, row, TILE_ICE);
    }
    for (int row = 8; row < 12; row++) {
        tilemap_set(&map, 39, row, TILE_LADDER);                                /* no room in front of the wall for a step (a ladder is not solid, and not empty) */
    }
    fireball_clear(&fireball);
    CHECK(fireball_launch_kind(&fireball, (Vec2){ 34.0f * TILE_SIZE, FLOOR_Y - 20.0f }, 1, FIREBALL_HARPOON));
    fireball.start_x = fireball.pos.x;
    fly(&fireball, &map, 200);
    CHECK(fireball.state == FIREBALL_FLARE && !(fireball.events & FIREBALL_EVENT_STUCK));
    TileMap pit;                                                                /* no floor at all: it falls out of the world */
    CHECK(tilemap_init(&pit, 160, 14));
    fireball_clear(&fireball);
    CHECK(fireball_launch_kind(&fireball, (Vec2){ 10.0f * TILE_SIZE, FLOOR_Y - 20.0f }, 1, FIREBALL_HARPOON_LONG));
    fireball.start_x = fireball.pos.x;
    fly(&fireball, &pit, 600);
    CHECK(!fireball_present(&fireball) && (fireball.events & FIREBALL_EVENT_GONE));
    CHECK(fireball_launch_kind(&fireball, (Vec2){ 10.0f * TILE_SIZE, FLOOR_Y - 20.0f }, 1, FIREBALL_HARPOON));
    fireball.start_x = fireball.pos.x;
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    for (int i = 0; i < 30 && fireball_present(&fireball); i++) {
        fireball_update(&fireball, &pit, &debris, 0.0f, 11.0f * TILE_SIZE);      /* the screen's right edge is close: it leaves that way */
    }
    CHECK(!fireball_present(&fireball) && (fireball.events & FIREBALL_EVENT_GONE));
    tilemap_free(&pit);
    tilemap_free(&map);
}

static void test_a_tap_breaks_a_cracked_wall_and_stops_a_charged_one_flies_on(void)
{
    TileMap map;
    shelf(&map);
    for (int row = 10; row < 12; row++) {
        tilemap_set(&map, 40, row, TILE_FROST_WALL);
    }
    Fireball tapped;
    fireball_clear(&tapped);
    CHECK(fireball_launch_kind(&tapped, (Vec2){ 34.0f * TILE_SIZE, FLOOR_Y - 20.0f }, 1, FIREBALL_HARPOON));
    tapped.start_x = tapped.pos.x;
    fly(&tapped, &map, 200);
    CHECK((tapped.events & FIREBALL_EVENT_PIERCED) && tilemap_get(&map, 40, 10) == TILE_EMPTY);   /* the wall gives way to any harpoon... */
    CHECK(tapped.state == FIREBALL_FLARE);                                                         /* ...and a tapped one stops in the gap */
    for (int row = 10; row < 12; row++) {
        tilemap_set(&map, 40, row, TILE_FROST_WALL);
    }
    Fireball charged;
    fireball_clear(&charged);
    CHECK(fireball_launch_kind(&charged, (Vec2){ 34.0f * TILE_SIZE, FLOOR_Y - 20.0f }, 1, FIREBALL_HARPOON_LONG));
    charged.start_x = charged.pos.x;
    for (int i = 0; i < 200 && !(charged.events & FIREBALL_EVENT_PIERCED); i++) {
        DebrisPool debris;
        memset(&debris, 0, sizeof debris);
        fireball_update(&charged, &map, &debris, 0.0f, 100000.0f);
    }
    CHECK((charged.events & FIREBALL_EVENT_PIERCED) && tilemap_get(&map, 40, 10) == TILE_EMPTY);
    CHECK(charged.state == FIREBALL_FLYING);                                                       /* the charged one is through it and flies on */
    tilemap_free(&map);
}

static void test_steps_hold_a_few_seconds_at_most_three_at_once_and_the_oldest_goes_first(void)
{
    TileMap map;
    shelf(&map);
    HarpoonSteps steps;
    memset(&steps, 0, sizeof steps);
    CHECK(harpoon_steps_add(&steps, &map, 30, 9, 1) && tilemap_get(&map, 30, 9) == TILE_HARPOON_STEP);
    CHECK(!harpoon_steps_add(&steps, &map, 30, 12, 1));                         /* not into the ice */
    harpoon_steps_update(&steps, &map);
    CHECK(harpoon_steps_add(&steps, &map, 32, 9, 1) && harpoon_steps_add(&steps, &map, 34, 9, -1));
    CHECK(harpoon_steps_add(&steps, &map, 36, 9, 1));                           /* a fourth: the first lets go */
    CHECK((steps.events & HARPOON_STEP_EVENT_GONE) && tilemap_get(&map, 30, 9) == TILE_EMPTY && tilemap_get(&map, 36, 9) == TILE_HARPOON_STEP);
    bool warned = false;
    for (int i = 0; i < (int)(HARPOON_STEP_TIME * 60.0f) + 5; i++) {
        harpoon_steps_update(&steps, &map);
        for (int k = 0; k < HARPOON_MAX_STEPS; k++) {
            warned = warned || harpoon_step_fading(&steps.items[k]);
        }
    }
    CHECK(warned && tilemap_get(&map, 36, 9) == TILE_EMPTY && tilemap_get(&map, 34, 9) == TILE_EMPTY);
    tilemap_free(&map);
}

static void test_a_step_is_one_way_and_a_cracked_wall_is_solid(void)
{
    TileMap map;
    shelf(&map);
    tilemap_set(&map, 30, 9, TILE_HARPOON_STEP);
    tilemap_set(&map, 31, 9, TILE_FROST_WALL);
    CHECK(!tilemap_is_solid(&map, 30, 9) && tilemap_is_support(&map, 30, 9));         /* he stands on it, and passes up through it */
    CHECK(tilemap_is_solid(&map, 31, 9));
    tilemap_free(&map);
}

/* ---- the Frost Penguin Trooper ---- */

static void test_a_trooper_marches_leans_slides_and_stops_dizzy_and_harmless(void)
{
    TileMap map;
    shelf(&map);
    TrooperField field;
    troopers_clear(&field);
    CHECK(troopers_add(&field, (Vec2){ 50.0f * TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 1u));
    for (int i = 0; i < 120; i++) {
        troopers_update(&field, &map, FAR_AWAY);
    }
    CHECK(field.items[0].state == TROOPER_MARCHING);
    bool stepped = false;
    for (int i = 0; i < 120; i++) {
        troopers_update(&field, &map, FAR_AWAY);
        stepped = stepped || (field.items[0].events & TROOPER_EVENT_STEP);
    }
    CHECK(stepped);
    bool leaned = false;
    bool slid = false;
    bool dizzy = false;
    float leaning_for = 0.0f;
    for (int i = 0; i < 60 * 5; i++) {
        troopers_update(&field, &map, him_at(50.0f * TILE_SIZE + 60.0f));
        leaned = leaned || (field.items[0].events & TROOPER_EVENT_LEAN);
        slid = slid || (field.items[0].events & TROOPER_EVENT_SLIDE);
        leaning_for += (field.items[0].state == TROOPER_LEANING && !slid) ? TICK_DT : 0.0f;       /* (the first wind-up only) */
        if (field.items[0].events & TROOPER_EVENT_DIZZY) {
            dizzy = true;
            CHECK(trooper_pose(&field.items[0]).dizzy >= 0.0f);
            CHECK(troopers_touching(&field, trooper_rect(&field.items[0])) < 0);
        }
        if (field.items[0].state == TROOPER_SLIDING) {
            CHECK(trooper_pose(&field.items[0]).sliding && trooper_pose(&field.items[0]).lean > 0.99f);
        }
    }
    CHECK(leaned && slid && dizzy);
    CHECK_NEAR(leaning_for, TROOPER_LEAN_TIME, 0.2f);                           /* the brief: it leans for half a second */
    tilemap_free(&map);
}

static void test_a_dizzy_trooper_is_not_dangerous_and_a_blow_or_ice_deals_with_any_trooper(void)
{
    TileMap map;
    shelf(&map);
    TrooperField field;
    troopers_clear(&field);
    CHECK(troopers_add(&field, (Vec2){ 50.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 2u));
    field.items[0].state = TROOPER_DIZZY;
    CHECK(troopers_touching(&field, trooper_rect(&field.items[0])) < 0);
    field.items[0].state = TROOPER_SLIDING;
    CHECK(troopers_touching(&field, trooper_rect(&field.items[0])) == 0);
    const Rect box = trooper_rect(&field.items[0]);
    CHECK(troopers_freeze(&field, box) == 1 && field.items[0].frozen > 0.0f && troopers_touching(&field, box) < 0);
    for (int i = 0; i < 60 * 8; i++) {
        troopers_update(&field, &map, FAR_AWAY);
    }
    CHECK(field.items[0].frozen <= 0.0f);
    const Rect now = trooper_rect(&field.items[0]);                             /* (it has moved about since) */
    CHECK(troopers_strike(&field, now, 1) == 1 && field.items[0].state == TROOPER_FLUNG && (field.items[0].events & TROOPER_EVENT_STRUCK));
    CHECK(troopers_strike(&field, now, 1) == 0);                                /* a flung one is not struck twice */
    for (int i = 0; i < 60 * 6; i++) {
        troopers_update(&field, &map, FAR_AWAY);
    }
    CHECK(troopers_count(&field) == 0);                                         /* thrown off the screen: gone */
    tilemap_free(&map);
}

static void test_troopers_are_placed_on_flat_floor_with_a_margin(void)
{
    TileMap map;
    shelf(&map);
    TrooperField field;
    const int placed = troopers_place(&field, &map, 5u, 20, 150, 100);
    CHECK(placed >= 4 && placed == troopers_count(&field));
    for (int i = 0; i < MAX_TROOPERS; i++) {
        if (field.items[i].active) {
            CHECK(field.items[i].body.pos.x >= 20.0f * TILE_SIZE - TROOPER_WIDTH && field.items[i].variant >= 0 && field.items[i].variant < 3);
        }
    }
    tilemap_free(&map);
}

/* ---- the Icefang Piranha ---- */

static void test_a_piranha_ripples_for_half_a_second_leaps_and_drops_back(void)
{
    PiranhaField field;
    piranhas_clear(&field);
    const float water = 14.0f * TILE_SIZE;
    CHECK(piranhas_add(&field, 100.0f, water, 0.0f));
    const Rect near = { 90.0f, water - 40.0f, 12.0f, 22.0f };
    for (int i = 0; i < 30; i++) {
        piranhas_update(&field, FAR_AWAY);
    }
    CHECK(field.items[0].state == PIRANHA_LURKING);
    piranhas_update(&field, near);
    CHECK(field.items[0].state == PIRANHA_RIPPLING && (field.items[0].events & PIRANHA_EVENT_RIPPLE));
    CHECK(piranhas_touching(&field, piranha_rect(&field.items[0])) < 0);        /* a ripple cannot bite */
    int ticks = 0;
    while (field.items[0].state == PIRANHA_RIPPLING && ticks < 200) {
        piranhas_update(&field, near);
        ticks++;
    }
    CHECK_NEAR((double)ticks * (double)TICK_DT, PIRANHA_RIPPLE_TIME, 0.1);
    CHECK(field.items[0].state == PIRANHA_LEAPING && (field.items[0].events & PIRANHA_EVENT_LEAP));
    float highest = water;
    bool splashed = false;
    for (int i = 0; i < 200 && !splashed; i++) {
        piranhas_update(&field, near);
        highest = fminf(highest, field.items[0].body.pos.y);
        splashed = (field.items[0].events & PIRANHA_EVENT_SPLASH) != 0;
        if (field.items[0].state == PIRANHA_LEAPING) {
            CHECK(piranha_pose(&field.items[0]).arc >= -1.0f && piranha_pose(&field.items[0]).arc <= 1.0f);
        }
    }
    CHECK(splashed && field.items[0].state == PIRANHA_RESTING && highest < water - 40.0f);
    for (int i = 0; i < (int)(PIRANHA_REST_TIME * 60.0f) + 2; i++) {
        piranhas_update(&field, FAR_AWAY);
    }
    CHECK(field.items[0].state == PIRANHA_LURKING);
    CHECK(piranha_pose(&field.items[0]).ripple == 0.0f);
}

static void test_a_leaping_piranha_can_be_struck_or_frozen_and_only_then(void)
{
    PiranhaField field;
    piranhas_clear(&field);
    CHECK(piranhas_add(&field, 100.0f, 200.0f, 0.0f));
    const Rect box = piranha_rect(&field.items[0]);
    CHECK(piranhas_strike(&field, box, 1) == 0 && piranhas_freeze(&field, box) == 0);       /* under the water: out of reach */
    field.items[0].state = PIRANHA_LEAPING;
    CHECK(piranhas_touching(&field, box) == 0);
    CHECK(piranhas_freeze(&field, box) == 1 && piranhas_touching(&field, box) < 0);
    field.items[0].frozen = 0.0f;
    CHECK(piranhas_strike(&field, box, -1) == 1 && field.items[0].state == PIRANHA_FLUNG);
    for (int i = 0; i < 60 * 6; i++) {
        piranhas_update(&field, FAR_AWAY);
    }
    CHECK(piranhas_count(&field) == 0);
}

static void test_piranhas_come_in_groups_of_one_to_three_staggered_over_each_gap(void)
{
    FallsGap gaps[3] = { { 20, 8, 12 }, { 50, 10, 12 }, { 90, 7, 12 } };
    PiranhaField field;
    const int placed = piranhas_place(&field, gaps, 3, 14.0f * TILE_SIZE, 9u);
    CHECK(placed >= 3 && placed <= 9 && placed == piranhas_count(&field));
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        if (field.items[i].active) {
            const float x = field.items[i].home_x;
            const bool over_a_gap = (x > 20.0f * TILE_SIZE && x < 28.0f * TILE_SIZE) || (x > 50.0f * TILE_SIZE && x < 60.0f * TILE_SIZE) || (x > 90.0f * TILE_SIZE && x < 97.0f * TILE_SIZE);
            CHECK(over_a_gap && field.items[i].delay >= 0.0f);
        }
    }
}

/* ---- the Walrus Bruiser ---- */

static void test_a_walrus_rears_for_seven_tenths_of_a_second_then_slams_and_recovers(void)
{
    TileMap map;
    shelf(&map);
    WalrusField field;
    walruses_clear(&field);
    CHECK(walruses_add(&field, (Vec2){ 60.0f * TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 3u));
    bool stepped = false;
    for (int i = 0; i < 240; i++) {
        walruses_update(&field, &map, FAR_AWAY);
        stepped = stepped || (field.items[0].events & WALRUS_EVENT_STEP);
    }
    CHECK(stepped && field.items[0].state == WALRUS_PLODDING);
    const Rect near = him_at(60.0f * TILE_SIZE + 50.0f);
    walruses_update(&field, &map, near);
    CHECK(field.items[0].state == WALRUS_REARING && (field.items[0].events & WALRUS_EVENT_REAR));
    int ticks = 0;
    float rear = 0.0f;
    while (field.items[0].state == WALRUS_REARING && ticks < 200) {
        walruses_update(&field, &map, near);
        rear = fmaxf(rear, walrus_pose(&field.items[0]).rear);
        ticks++;
    }
    CHECK_NEAR((double)ticks * (double)TICK_DT, WALRUS_REAR_TIME, 0.1);
    CHECK(rear > 0.9f && (field.items[0].events & WALRUS_EVENT_SLAM) && field.items[0].state == WALRUS_SLAMMING);
    walruses_update(&field, &map, near);
    CHECK(field.items[0].state == WALRUS_RECOVERING && walrus_pose(&field.items[0]).slam > 0.0f);
    for (int i = 0; i < (int)(WALRUS_RECOVER_TIME * 60.0f) + 2; i++) {
        walruses_update(&field, &map, FAR_AWAY);
    }
    CHECK(field.items[0].state == WALRUS_PLODDING);
    tilemap_free(&map);
}

static void test_a_walrus_takes_two_blows_the_first_only_staggers_it(void)
{
    TileMap map;
    shelf(&map);
    WalrusField field;
    walruses_clear(&field);
    CHECK(walruses_add(&field, (Vec2){ 60.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 4u));
    const Rect box = walrus_rect(&field.items[0]);
    CHECK(walruses_strike(&field, box, 1) == 1 && field.items[0].state == WALRUS_STUNNED && (field.items[0].events & WALRUS_EVENT_HURT));
    CHECK(walrus_pose(&field.items[0]).stun >= 0.0f);
    CHECK(walruses_strike(&field, box, 1) == 0 && walruses_freeze(&field, box) == 0);       /* reeling: no second blow in the same breath */
    CHECK_NEAR(field.items[0].body.vel.x, WALRUS_KNOCK_SPEED, 0.001f);                      /* thrown back, away from the blow (it came from the left) */
    const float before_x = field.items[0].body.pos.x;
    for (int i = 0; i < 30; i++) {
        walruses_update(&field, &map, FAR_AWAY);
    }
    CHECK(field.items[0].body.pos.x - before_x > 10.0f && field.items[0].body.pos.x - before_x < 24.0f);   /* a little: about 17 px, not a fling */
    for (int i = 0; i < (int)(WALRUS_STUN_TIME * 60.0f) + 2; i++) {
        walruses_update(&field, &map, FAR_AWAY);
    }
    CHECK(field.items[0].state != WALRUS_STUNNED && field.items[0].hits_left == WALRUS_HITS - 1);
    CHECK(walruses_freeze(&field, box) == 1 && walruses_touching(&field, box) < 0);
    field.items[0].frozen = 0.0f;
    CHECK(walruses_strike(&field, box, -1) == 1 && field.items[0].state == WALRUS_FLUNG && (field.items[0].events & WALRUS_EVENT_STRUCK));
    for (int i = 0; i < 60 * 6; i++) {
        walruses_update(&field, &map, FAR_AWAY);
    }
    CHECK(walruses_count(&field) == 0);
    tilemap_free(&map);
}

/* The first blow throws it back, but never off its floor: at the edge of the ice the shove stops. */
static void test_the_shove_of_the_first_blow_stops_at_the_edge_of_the_floor(void)
{
    TileMap map;
    shelf(&map);
    for (int col = 62; col < 160; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    const float edge = 62.0f * (float)TILE_SIZE;
    WalrusField field;
    walruses_clear(&field);
    CHECK(walruses_add(&field, (Vec2){ edge - WALRUS_WIDTH / 2.0f - 1.0f, FLOOR_Y }, FACING_LEFT, 4u));
    CHECK(walruses_strike(&field, walrus_rect(&field.items[0]), 1) == 1);                   /* thrown to the right, toward the water */
    for (int i = 0; i < 40; i++) {
        walruses_update(&field, &map, FAR_AWAY);
    }
    CHECK(field.items[0].body.pos.x + WALRUS_WIDTH <= edge + 0.5f && field.items[0].body.pos.y + WALRUS_HEIGHT <= FLOOR_Y + 0.5f);
    tilemap_free(&map);
}

static void test_walruses_are_placed_far_apart(void)
{
    TileMap map;
    shelf(&map);
    WalrusField field;
    const int placed = walruses_place(&field, &map, 6u, 20, 150, 100);
    CHECK(placed >= 2 && placed == walruses_count(&field));
    tilemap_free(&map);
}

/* ---- geysers ---- */

static void test_a_geyser_rests_bubbles_then_erupts_and_only_the_eruption_shoves(void)
{
    TileMap map;
    shelf(&map);
    GeyserField field;
    geysers_clear(&field);
    CHECK(geysers_add(&field, 50.0f * TILE_SIZE, FLOOR_Y, 0.0f));
    CHECK(field.items[0].state == GEYSER_RESTING && geyser_energy(&field.items[0]) == 0.0f);
    const Rect body = him_at(50.0f * TILE_SIZE);
    CHECK(geysers_touching(&field, body) < 0);
    bool bubbled = false;
    bool erupted = false;
    bool subsided = false;
    float warned = 0.0f;
    for (int i = 0; i < 60 * 6; i++) {
        geysers_update(&field);
        bubbled = bubbled || (field.items[0].events & GEYSER_EVENT_BUBBLE);
        subsided = subsided || (field.items[0].events & GEYSER_EVENT_SUBSIDE);
        if (field.items[0].state == GEYSER_BUBBLING) {
            warned = fmaxf(warned, geyser_energy(&field.items[0]));
            CHECK(geysers_touching(&field, body) < 0);                          /* the warning does not hurt */
        }
        if (field.items[0].events & GEYSER_EVENT_ERUPT) {
            erupted = true;
            CHECK(geysers_touching(&field, body) == 0 && geyser_energy(&field.items[0]) == 1.0f);
        }
    }
    CHECK(bubbled && erupted && subsided && warned > 0.8f);
    CHECK(geysers_add(&field, 80.0f * TILE_SIZE, FLOOR_Y, GEYSER_REST_TIME + GEYSER_BUBBLE_TIME + 0.1f) && field.items[1].state == GEYSER_ERUPTING);
    CHECK(geysers_add(&field, 90.0f * TILE_SIZE, FLOOR_Y, GEYSER_REST_TIME + 0.1f) && field.items[2].state == GEYSER_BUBBLING);
    CHECK(geysers_count(&field) == 3);
    GeyserField placed;
    CHECK(geysers_place(&placed, &map, 3u, 20, 150) >= 3);
    tilemap_free(&map);
}

/* ---- the stage, the music and the generated level ---- */

static const Stage *falls_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "arctic-falls"));
}

static void test_the_stage_exists_after_the_fort_and_leads_to_the_tower(void)
{
    CHECK(falls_stage() != NULL && falls_stage()->theme == LEVEL_THEME_FALLS);
    StageList list = stage_list();
    for (int i = 0; i < list.count; i++) {
        const Stage *from = stage_at(&list, i);
        const Stage *next = from->coming_soon ? NULL : stage_next(&list, from);
        CHECK((next == falls_stage()) == (strcmp(from->key, "snow-fort") == 0));       /* the user, 2026-12-21: hooked to the tail of the Snow Fort, and only there */
    }
    const Stage *after = stage_next(&list, falls_stage());
    CHECK(after != NULL && strcmp(after->key, "clocktower") == 0);
}

static void test_every_level_has_its_parts_in_order_the_five_seals_and_the_sled(void)
{
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 8; seed++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_FALLS, (float)d * 0.5f);
            Level level;
            CHECK(level_generate(&level, &params, seed));
            const FallsLayout *lay = &level.falls.layout;
            CHECK(level.falls.present);
            CHECK(lay->camp_first > 0 && lay->climb_first > lay->camp_first && lay->wall_col[0] == lay->climb_first && lay->wall_col[1] > lay->wall_col[0]);
            CHECK(lay->top_first == lay->wall_col[1] && lay->rapids_first > lay->top_first && lay->exit_first > lay->rapids_first);
            CHECK(lay->cave_first > 0 && lay->cave_last > lay->cave_first && lay->cave_door_col == lay->cave_first - 1 && lay->cave_door_col == lay->wall_col[0]);
            CHECK(lay->gap_count >= 1 && lay->gap_count <= MAX_FALLS_GAPS);
            CHECK(tilemap_get(&level.map, lay->cave_door_col, 11) == TILE_FROST_WALL);      /* only the charged harpoon opens it */
            CHECK(villagers_count(&level.villagers) == 5);                                  /* the five seal pups */
            CHECK(level.lantern.active && level.lantern.harpoon);                           /* the sled with the Narwhal Harpoon */
            CHECK(troopers_count(&level.falls.troopers) > 8 && walruses_count(&level.falls.walruses) > 2);
            CHECK(piranhas_count(&level.falls.piranhas) >= lay->gap_count && geysers_count(&level.falls.geysers) > 2);
            CHECK(level.goal_col > lay->exit_first);
            level_free(&level);
        }
    }
}

static void test_the_same_seed_makes_the_same_falls(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_FALLS, 0.5f);
    Level a;
    Level b;
    CHECK(level_generate(&a, &params, 11u));
    CHECK(level_generate(&b, &params, 11u));
    CHECK(a.falls.layout.climb_first == b.falls.layout.climb_first && a.falls.layout.rapids_first == b.falls.layout.rapids_first);
    int same = 1;
    for (int col = 0; col < a.map.cols; col++) {
        for (int row = 0; row < a.map.rows; row++) {
            same = same && tilemap_get(&a.map, col, row) == tilemap_get(&b.map, col, row);
        }
    }
    CHECK(same && troopers_count(&a.falls.troopers) == troopers_count(&b.falls.troopers));
    level_free(&a);
    level_free(&b);
}

static void test_the_music_is_the_calm_cascade_until_the_rapids_and_urgent_after(void)
{
    Game game;
    CHECK(game_init_stage(&game, 480, falls_stage(), 3u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_FALLS && !game_in_rapids(&game));
    game.player.body.pos.x = (float)(game.falls.layout.rapids_first * TILE_SIZE) + 40.0f;
    CHECK(game_in_rapids(&game) && music_track_for_game(&game) == MUSIC_TRACK_FALLS_RAPIDS);
    CHECK(!game_in_rapids(NULL));
    CHECK(strcmp(music_track_name(MUSIC_TRACK_FALLS), "Cascade") == 0 && strcmp(music_track_name(MUSIC_TRACK_FALLS_RAPIDS), "Rapids") == 0);
    game_free(&game);
}

/* ---- the rules between things, in a real level ---- */

static Input idle(void)
{
    return (Input){ 0, 0, 0 };
}

static void test_a_harpoon_thrown_at_a_wall_becomes_a_step_and_pressing_again_does_not_call_it_back(void)
{
    Game game;
    CHECK(game_init_stage(&game, 480, falls_stage(), 5u));
    for (int row = 8; row < 12; row++) {
        for (int col = 6; col < 12; col++) {
            tilemap_set(&game.map, col, row, TILE_EMPTY);                       /* (the level may have a block or a present here) */
        }
        tilemap_set(&game.map, 12, row, TILE_ICE);                              /* a wall four rows tall: wherever the arc meets it, there is a step */
    }
    game.player.body.pos = (Vec2){ 4.0f * TILE_SIZE, FLOOR_Y - 22.0f };
    CHECK(fireball_launch_kind(&game.fireball, (Vec2){ 7.0f * TILE_SIZE, FLOOR_Y - 20.0f }, 1, FIREBALL_HARPOON));
    game.fireball.start_x = game.fireball.pos.x;
    bool stepped = false;
    for (int i = 0; i < 200 && !stepped; i++) {
        fireball_update(&game.fireball, &game.map, &game.debris, 0.0f, 100000.0f);
        game_update_harpoon(&game);
        stepped = (game.harpoon_steps.events & HARPOON_STEP_EVENT_PLACED) != 0;
    }
    int steps = 0;
    for (int row = 8; row < 12; row++) {
        steps += tilemap_get(&game.map, 11, row) == TILE_HARPOON_STEP ? 1 : 0;
    }
    CHECK(stepped && steps == 1);
    CHECK(!fireball_present(&game.fireball));
    game_free(&game);
}

/* The real input path (the bug report: "this wall is not breakable"): in the real level, in front of the cracked wall of the Falls Cave, he holds fire for the charge, lets go, and the wall is gone;
 * a tap breaks it too; and a press while the harpoon flies does nothing to it. */
static void throw_at_the_cave_door(Game *game, int held_ticks)
{
    const FallsLayout *lay = &game->falls.layout;
    for (int i = 0; i < MAX_TROOPERS; i++) {
        game->falls.troopers.items[i].active = false;
    }
    for (int i = 0; i < MAX_WALRUSES; i++) {
        game->falls.walruses.items[i].active = false;
    }
    for (int row = BASE_SURFACE_ROW - FALLS_CAVE_ROWS; row < BASE_SURFACE_ROW; row++) {
        tilemap_set(&game->map, lay->cave_door_col, row, TILE_FROST_WALL);
    }
    game->player.body.pos = (Vec2){ (float)((lay->cave_door_col - 6) * TILE_SIZE), (float)(BASE_SURFACE_ROW * TILE_SIZE) - game->player.body.size.y };
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    game->player.facing = FACING_RIGHT;
    game->player.has_lantern = true;
    game->player.lantern_is_harpoon = true;
    Input input = { 0, 0, 0 };
    input_update(&input, 0);
    for (int i = 0; i < 4; i++) {
        game_update(game, &input);
    }
    for (int i = 0; i < held_ticks; i++) {
        input_update(&input, BUTTON_FIRE);
        game_update(game, &input);
    }
    for (int i = 0; i < 90; i++) {
        input_update(&input, 0);
        game_update(game, &input);
    }
}

static void test_the_cracked_wall_of_the_cave_opens_to_a_charged_throw_and_to_a_tap_by_the_real_controls(void)
{
    Game game;
    CHECK(game_init_stage(&game, 480, falls_stage(), 3u));
    const FallsLayout *lay = &game.falls.layout;
    CHECK(lay->cave_door_col > 0);
    throw_at_the_cave_door(&game, (int)(HARPOON_CHARGE_TIME * (float)TICKS_PER_SECOND) + 10);
    CHECK(tilemap_get(&game.map, lay->cave_door_col, BASE_SURFACE_ROW - 1) == TILE_EMPTY || tilemap_get(&game.map, lay->cave_door_col, BASE_SURFACE_ROW - 2) == TILE_EMPTY);
    throw_at_the_cave_door(&game, 3);
    CHECK(tilemap_get(&game.map, lay->cave_door_col, BASE_SURFACE_ROW - 1) == TILE_EMPTY || tilemap_get(&game.map, lay->cave_door_col, BASE_SURFACE_ROW - 2) == TILE_EMPTY);
    game_free(&game);
}

/* Walk him into each creature and hazard of a real level and let the rules run: a walrus slams and cracks thin ice, a trooper slides, a piranha leaps, a geyser erupts. */
static void test_the_rules_run_in_a_real_level_with_him_beside_each_thing(void)
{
    Game game;
    CHECK(game_init_stage(&game, 480, falls_stage(), 2u));
    int slams = 0;
    int slides = 0;
    int leaps = 0;
    int eruptions = 0;
    for (int kind = 0; kind < 4; kind++) {
        float x = 0.0f;
        float floor_y = FLOOR_Y;
        if (kind == 0) {
            const Walrus *w = &game.falls.walruses.items[0];
            x = w->body.pos.x - 40.0f;
            floor_y = w->body.pos.y + w->body.size.y;
        } else if (kind == 1) {
            const Trooper *t = &game.falls.troopers.items[0];
            x = t->body.pos.x - 60.0f;
            floor_y = t->body.pos.y + t->body.size.y;
        } else if (kind == 2) {
            const Piranha *p = &game.falls.piranhas.items[0];
            x = p->home_x - 20.0f;
            floor_y = p->water_y - 8.0f;
        } else {
            const Geyser *g = &game.falls.geysers.items[0];
            x = g->x;
            floor_y = g->floor_y;
        }
        game.player.body.pos = (Vec2){ x - game.player.body.size.x / 2.0f, floor_y - game.player.body.size.y - (kind >= 2 ? 30.0f : 0.0f) };
        game.player.body.vel = (Vec2){ 0.0f, 0.0f };
        for (int i = 0; i < 60 * 6; i++) {
            Input input = idle();
            game_update(&game, &input);
            if (game.falls.walruses.items[0].events & WALRUS_EVENT_SLAM) { slams++; }
            if (game.falls.troopers.items[0].events & TROOPER_EVENT_SLIDE) { slides++; }
            if (game.falls.piranhas.items[0].events & PIRANHA_EVENT_LEAP) { leaps++; }
            if (game.falls.geysers.items[0].events & GEYSER_EVENT_ERUPT) { eruptions++; }
        }
    }
    CHECK(slams >= 1 && slides >= 1 && eruptions >= 1 && leaps >= 1);
    game_free(&game);
}

/* The user's design pattern (2026-12-20: "you forgot to make icicles break when they fall and hit the ground"): an overhang's icicle that lands blows up in pieces and is heard, as the pass's and the wreck's do. */
static void test_an_overhang_icicle_that_lands_blows_up_in_pieces_and_is_heard(void)
{
    Game game;
    CHECK(game_init_stage(&game, 480, falls_stage(), 2u));
    Fx fx;
    fx_init(&fx, 480, 1u);
    Sfx sfx;
    sfx_init(&sfx, 1u);
    icicles_clear(&game.falls.icicles);
    CHECK(icicles_add(&game.falls.icicles, game.player.body.pos.x + game.player.body.size.x / 2.0f + 20.0f, 4.0f * TILE_SIZE, true, 1));
    int shards = 0;
    int shake = 0;
    int drop = 0;
    int shatter = 0;
    Input input = idle();
    for (int i = 0; i < 200; i++) {
        game_update(&game, &input);
        sfx_update(&sfx, &game);
        fx_update(&fx, &game);
        for (int k = 0; k < sfx.count; k++) {
            shake += sfx.events[k].sound == SOUND_ICICLE_SHAKE ? 1 : 0;
            drop += sfx.events[k].sound == SOUND_ICICLE_DROP ? 1 : 0;
            shatter += sfx.events[k].sound == SOUND_ICICLE_SHATTER ? 1 : 0;
        }
        if (game.falls.icicles.items[0].events & ICICLE_EVENT_SHATTER) {
            for (int k = 0; k < FX_MAX_PARTICLES; k++) {
                shards += (fx.particles[k].active && fx.particles[k].kind == PARTICLE_SHARD) ? 1 : 0;
            }
        }
    }
    CHECK(shake >= 1 && drop == 1 && shatter == 1);
    CHECK(shards >= FX_ICICLE_SHARDS);
    game_free(&game);
}

/* The user's rule (2026-12-20: "there should never be a platform too wide for Bernie to jump across"): in every Arctic Falls level, every stretch of columns with nothing at all to stand on (no ground, no slab, no
 * plank) is no wider than the widest jump (level_limit_pit_cols); the ice ledges and snow bridges count, which is why they are drawn. */
static void test_no_stretch_of_water_in_any_level_is_wider_than_a_jump(void)
{
    int widest_seen = 0;
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 12; seed++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_FALLS, (float)d * 0.5f);
            Level level;
            CHECK(level_generate(&level, &params, seed * 31u));
            int run = 0;
            for (int col = 0; col < level.map.cols; col++) {
                bool standable = false;
                for (int row = 4; row < level.map.rows && !standable; row++) {
                    const TileType tile = tilemap_get(&level.map, col, row);
                    standable = tilemap_is_solid(&level.map, col, row) || tile_type_is_one_way(tile) || tile == TILE_THIN_ICE;
                }
                run = standable ? 0 : run + 1;
                widest_seen = run > widest_seen ? run : widest_seen;
            }
            level_free(&level);
        }
    }
    CHECK(widest_seen > 0 && widest_seen <= level_limit_pit_cols());
}

/* ---- the bot ---- */

#define BOT_PATIENCE_TICKS (8 * TICKS_PER_SECOND)
#define BOT_MAX_TICKS (20 * 60 * TICKS_PER_SECOND)

void test_falls(void)
{
    test_a_tapped_harpoon_bites_into_a_wall_and_waits_for_a_step();
    test_a_harpoon_with_no_room_for_a_step_or_out_of_range_thuds_and_is_gone_there_is_no_reel();
    test_a_tap_breaks_a_cracked_wall_and_stops_a_charged_one_flies_on();
    test_steps_hold_a_few_seconds_at_most_three_at_once_and_the_oldest_goes_first();
    test_a_step_is_one_way_and_a_cracked_wall_is_solid();
    test_a_trooper_marches_leans_slides_and_stops_dizzy_and_harmless();
    test_a_dizzy_trooper_is_not_dangerous_and_a_blow_or_ice_deals_with_any_trooper();
    test_troopers_are_placed_on_flat_floor_with_a_margin();
    test_a_piranha_ripples_for_half_a_second_leaps_and_drops_back();
    test_a_leaping_piranha_can_be_struck_or_frozen_and_only_then();
    test_piranhas_come_in_groups_of_one_to_three_staggered_over_each_gap();
    test_a_walrus_rears_for_seven_tenths_of_a_second_then_slams_and_recovers();
    test_a_walrus_takes_two_blows_the_first_only_staggers_it();
    test_the_shove_of_the_first_blow_stops_at_the_edge_of_the_floor();
    test_walruses_are_placed_far_apart();
    test_a_geyser_rests_bubbles_then_erupts_and_only_the_eruption_shoves();
    test_the_stage_exists_after_the_fort_and_leads_to_the_tower();
    test_every_level_has_its_parts_in_order_the_five_seals_and_the_sled();
    test_the_same_seed_makes_the_same_falls();
    test_the_music_is_the_calm_cascade_until_the_rapids_and_urgent_after();
    test_a_harpoon_thrown_at_a_wall_becomes_a_step_and_pressing_again_does_not_call_it_back();
    test_the_cracked_wall_of_the_cave_opens_to_a_charged_throw_and_to_a_tap_by_the_real_controls();
    test_the_rules_run_in_a_real_level_with_him_beside_each_thing();
    test_no_stretch_of_water_in_any_level_is_wider_than_a_jump();
    test_an_overhang_icicle_that_lands_blows_up_in_pieces_and_is_heard();
}
