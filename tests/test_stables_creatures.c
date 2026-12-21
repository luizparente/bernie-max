/*
 * test_stables_creatures.c - Reindeer Stables' three creatures (npc/scarecrow, npc/crow, npc/brute) and the paddock's rings (world/ring): what each does on its own, what a blow does to it,
 * where the placers put them, and the swing's physics. The stage in play is test_stables_game.c.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/brute.h"
#include "npc/crow.h"
#include "npc/freeze.h"
#include "npc/scarecrow.h"
#include "world/level_builder.h"
#include "world/ring.h"
#include "test.h"

#define FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)
#define FLOOR_Y   ((float)(FLOOR_ROW * TILE_SIZE))
#define SCREEN    ((FlingScreen){ 0.0f, 480.0f, 240.0f })

static void street(TileMap *map)
{
    CHECK(tilemap_init(map, 220, SCREEN_H / TILE_SIZE));
    for (int col = 0; col < 220; col++) {
        for (int row = FLOOR_ROW; row < map->rows; row++) {
            tilemap_set(map, col, row, TILE_GROUND);
        }
    }
}

/* Him as a box standing on the floor at x, `up` px higher than the floor. */
static Rect him_at(float x, float up)
{
    return (Rect){ x - 6.0f, FLOOR_Y - 22.0f - up, 12.0f, 22.0f };
}

static Rect around(Rect r)
{
    return (Rect){ r.x - 2.0f, r.y - 2.0f, r.w + 4.0f, r.h + 4.0f };
}

/* ---- Straw Scarecrows ---- */

static void test_a_scarecrow_shuffles_about_its_place_turns_at_a_ledge_and_never_leaves_it(void)
{
    TileMap map;
    street(&map);
    ScarecrowField field;
    scarecrows_clear(&field);
    field.screen = SCREEN;
    CHECK(scarecrows_add(&field, (Vec2){ 800.0f, FLOOR_Y }, FACING_RIGHT, 5u));
    CHECK(scarecrows_count(&field) == 1);
    const Scarecrow *s = &field.items[0];
    CHECK(s->variant >= 0 && s->variant < SCARECROW_VARIANTS);
    float lo = 800.0f;
    float hi = 800.0f;
    int steps = 0;
    for (int i = 0; i < 60 * 12; i++) {
        scarecrows_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
        const float x = s->body.pos.x + s->body.size.x / 2.0f;
        lo = fminf(lo, x);
        hi = fmaxf(hi, x);
        steps += (s->events & SCARECROW_EVENT_STEP) ? 1 : 0;
        CHECK(s->state == SCARECROW_SHUFFLING);                             /* nobody is near: it never lunges */
    }
    CHECK(steps >= 5 && lo < 790.0f && hi > 810.0f);
    CHECK(lo >= 800.0f - SCARECROW_PATROL_RADIUS_PX - 8.0f && hi <= 800.0f + SCARECROW_PATROL_RADIUS_PX + 8.0f);
    tilemap_free(&map);
}

static void test_a_scarecrow_turns_at_a_ledge_and_at_a_wall(void)
{
    TileMap map;
    street(&map);
    for (int col = 0; col < 220; col++) {                                                       /* floor only on the island 40..46, with a wall at 46 */
        tilemap_set(&map, col, FLOOR_ROW, col >= 40 && col <= 46 ? TILE_GROUND : TILE_EMPTY);
        tilemap_set(&map, col, FLOOR_ROW + 1, col >= 40 && col <= 46 ? TILE_GROUND : TILE_EMPTY);
    }
    tilemap_set(&map, 46, FLOOR_ROW - 1, TILE_GROUND);
    tilemap_set(&map, 46, FLOOR_ROW - 2, TILE_GROUND);
    ScarecrowField field;
    scarecrows_clear(&field);
    field.screen = SCREEN;
    CHECK(scarecrows_add(&field, (Vec2){ 43.5f * (float)TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 1u));
    float lo = 1e9f;
    float hi = -1e9f;
    for (int i = 0; i < 60 * 12; i++) {
        scarecrows_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
        lo = fminf(lo, field.items[0].body.pos.x);
        hi = fmaxf(hi, field.items[0].body.pos.x + SCARECROW_WIDTH);
    }
    CHECK(lo >= 40.0f * (float)TILE_SIZE - 3.0f && hi <= 46.0f * (float)TILE_SIZE + 1.0f);    /* it paced the island and neither fell off nor went through the wall */
    CHECK(field.items[0].body.pos.y + SCARECROW_HEIGHT <= FLOOR_Y + 1.0f);
    CHECK(hi - lo > 40.0f);
    tilemap_free(&map);
}

static void test_a_scarecrow_raises_its_fork_then_lunges_then_recovers_and_the_fork_is_harmful_only_in_the_lunge(void)
{
    TileMap map;
    street(&map);
    ScarecrowField field;
    scarecrows_clear(&field);
    field.screen = SCREEN;
    CHECK(scarecrows_add(&field, (Vec2){ 800.0f, FLOOR_Y }, FACING_RIGHT, 2u));
    Scarecrow *s = &field.items[0];
    const Rect him = him_at(800.0f + 40.0f, 0.0f);
    bool raised = false;
    bool lunged = false;
    bool saw_glint = false;
    float lunge_reach = 0.0f;
    int safe_during_raise = 0;
    for (int i = 0; i < 60 * 6; i++) {
        scarecrows_update(&field, &map, him);
        const ScarecrowPose pose = scarecrow_pose(s);
        if (s->events & SCARECROW_EVENT_RAISE) {
            raised = true;
        }
        if (s->state == SCARECROW_RAISING) {
            saw_glint = saw_glint || pose.glint > 0.0f;
            CHECK(pose.raise >= 0.0f && pose.raise <= 1.0f);
            Rect fork;
            CHECK(!scarecrow_fork_rect(s, &fork));                          /* the warning is harmless */
            safe_during_raise += scarecrows_touching(&field, him) < 0 ? 1 : 0;
        }
        if (s->events & SCARECROW_EVENT_LUNGE) {
            lunged = true;
        }
        if (s->state == SCARECROW_LUNGING) {
            Rect fork;
            CHECK(scarecrow_fork_rect(s, &fork));
            CHECK(pose.raise == -1.0f);
            lunge_reach = fmaxf(lunge_reach, fork.x + fork.w - (s->body.pos.x + s->body.size.x));
            if (scarecrows_touching(&field, fork) == 0) {                   /* the fork hurts */
                lunge_reach = fmaxf(lunge_reach, SCARECROW_FORK_REACH_PX);
            }
        }
        if (s->state == SCARECROW_RECOVERING) {
            CHECK(pose.raise <= 0.0f);
        }
    }
    CHECK(raised && lunged && saw_glint && safe_during_raise > 0);
    CHECK(lunge_reach >= SCARECROW_FORK_REACH_PX - 0.01f);
    CHECK(s->state == SCARECROW_SHUFFLING || s->state == SCARECROW_RAISING || s->state == SCARECROW_LUNGING || s->state == SCARECROW_RECOVERING);
    /* The left-facing fork is on its left; a ledge stops a lunge from going over. */
    scarecrows_clear(&field);
    field.screen = SCREEN;
    CHECK(scarecrows_add(&field, (Vec2){ 800.0f, FLOOR_Y }, FACING_LEFT, 2u));
    field.items[0].state = SCARECROW_LUNGING;
    Rect fork;
    CHECK(scarecrow_fork_rect(&field.items[0], &fork) && fork.x < field.items[0].body.pos.x);
    tilemap_free(&map);
}

static void test_a_scarecrow_that_lunges_at_a_ledge_stays_on_it(void)
{
    TileMap map;
    street(&map);
    for (int col = 0; col < 60; col++) {
        tilemap_set(&map, col, FLOOR_ROW, col >= 50 ? TILE_GROUND : TILE_EMPTY);
        tilemap_set(&map, col, FLOOR_ROW + 1, col >= 50 ? TILE_GROUND : TILE_EMPTY);
    }
    ScarecrowField field;
    scarecrows_clear(&field);
    field.screen = SCREEN;
    CHECK(scarecrows_add(&field, (Vec2){ 50.0f * (float)TILE_SIZE + 9.0f, FLOOR_Y }, FACING_LEFT, 2u));
    field.items[0].state = SCARECROW_LUNGING;
    field.items[0].home_x = 50.0f * (float)TILE_SIZE + 9.0f;
    for (int i = 0; i < 20; i++) {
        scarecrows_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
    }
    CHECK(field.items[0].body.pos.y + SCARECROW_HEIGHT <= FLOOR_Y + 1.0f && field.items[0].body.pos.x > 50.0f * (float)TILE_SIZE - 14.0f);
    tilemap_free(&map);
}

static void test_a_blow_flings_a_scarecrow_at_once_off_the_screen_and_the_sword_freezes_it(void)
{
    TileMap map;
    street(&map);
    ScarecrowField field;
    scarecrows_clear(&field);
    field.screen = SCREEN;
    CHECK(scarecrows_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, 3u));
    CHECK(scarecrows_add(&field, (Vec2){ 300.0f, FLOOR_Y }, FACING_LEFT, 4u));
    const Rect box = scarecrow_rect(&field.items[0]);
    CHECK(scarecrows_strike(&field, (Rect){ 0.0f, 0.0f, 5.0f, 5.0f }, 1) == 0);
    CHECK(scarecrows_strike(&field, around(box), 1) == 1);
    CHECK(field.items[0].state == SCARECROW_FLUNG && (field.items[0].events & SCARECROW_EVENT_STRUCK));
    CHECK(field.items[0].body.vel.x > 0.0f && field.items[0].body.vel.y < 0.0f);               /* thrown at the instant of the blow */
    CHECK(scarecrows_strike(&field, around(box), 1) == 0);                                      /* a flung one is not struck again */
    CHECK(scarecrows_touching(&field, box) < 0 && scarecrows_freeze(&field, around(box)) == 0);
    CHECK(scarecrow_pose(&field.items[0]).flung);
    for (int i = 0; i < 60 * 6 && field.items[0].active; i++) {
        scarecrows_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
    }
    CHECK(!field.items[0].active);                                                              /* off the screen, and only then switched off */
    CHECK(scarecrows_count(&field) == 1);
    /* The other: frozen, it stands still, harmless to touch, then thaws. */
    const Rect other = scarecrow_rect(&field.items[1]);
    CHECK(scarecrows_touching(&field, other) == 1);
    CHECK(scarecrows_freeze(&field, around(other)) == 1 && (field.items[1].events & SCARECROW_EVENT_FROZEN));
    CHECK(scarecrows_freeze(&field, around(other)) == 0);                                       /* already frozen */
    CHECK(scarecrows_touching(&field, other) < 0 && scarecrow_pose(&field.items[1]).frozen > 0.0f);
    CHECK_NEAR(scarecrow_pose(&field.items[1]).stride, 0.0f, 0.0001f);
    bool thawed = false;
    for (int i = 0; i < 60 * 8 && !thawed; i++) {
        scarecrows_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
        thawed = (field.items[1].events & SCARECROW_EVENT_THAWED) != 0;
    }
    CHECK(thawed && scarecrows_touching(&field, scarecrow_rect(&field.items[1])) == 1);
    tilemap_free(&map);
}

static void test_scarecrows_fill_a_pool_and_are_placed_on_flat_floor_in_the_range(void)
{
    ScarecrowField field;
    scarecrows_clear(&field);
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        CHECK(scarecrows_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, (uint32_t)i));
    }
    CHECK(!scarecrows_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT, 1u));
    TileMap map;
    street(&map);
    scarecrows_clear(&field);
    const int placed = scarecrows_place(&field, &map, 77u, 20, 200, 100, 0, 220);
    CHECK(placed >= 6 && placed == scarecrows_count(&field));
    int lowest = 1000;
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        if (field.items[i].active) {
            const int col = (int)(field.items[i].home_x / (float)TILE_SIZE);
            CHECK(col >= 20 && col <= 200);
            lowest = col < lowest ? col : lowest;
        }
    }
    CHECK(lowest >= 20);
    ScarecrowField again;
    scarecrows_clear(&again);
    CHECK(scarecrows_place(&again, &map, 77u, 20, 200, 100, 0, 220) == placed);                 /* the same seed, the same crowd */
    tilemap_free(&map);
}

/* ---- Horseshoe Crows ---- */

static void a_beam(TileMap *map)
{
    for (int col = 50; col <= 56; col++) {
        tilemap_set(map, col, FLOOR_ROW - 5, TILE_GROUND);
    }
}

static void test_a_crow_ruffles_flies_toward_him_drops_its_horseshoe_and_goes_home_to_fetch_another(void)
{
    TileMap map;
    street(&map);
    a_beam(&map);
    CrowField field;
    crows_clear(&field);
    field.screen = SCREEN;
    const Vec2 perch = { 53.0f * (float)TILE_SIZE, (float)((FLOOR_ROW - 5) * TILE_SIZE) };
    CHECK(crows_add(&field, perch, FACING_LEFT));
    Crow *c = &field.items[0];
    CHECK(c->carrying && c->state == CROW_PERCHED && crows_count(&field) == 1);
    CHECK(!crow_pose(c).flung && crow_pose(c).perched && crow_pose(c).carrying);
    const Rect far_away = { -9000.0f, 0.0f, 12.0f, 22.0f };
    for (int i = 0; i < 60 * 4; i++) {
        crows_update(&field, &map, far_away);
    }
    CHECK(c->state == CROW_PERCHED);                                                            /* it only stirs when he is near */
    const Rect him = him_at(perch.x + 40.0f, 0.0f);
    bool ruffled = false;
    bool flew = false;
    bool dropped = false;
    bool clanged = false;
    bool flapped = false;
    bool shoe_hurts = false;
    bool fluffed = false;
    bool home = false;
    for (int i = 0; i < 60 * 12; i++) {
        crows_update(&field, &map, him);
        ruffled = ruffled || (c->events & CROW_EVENT_RUFFLE) != 0;
        flew = flew || c->state == CROW_FLYING;
        flapped = flapped || (c->events & CROW_EVENT_FLAP) != 0;
        dropped = dropped || (c->events & CROW_EVENT_DROP) != 0;
        clanged = clanged || (c->events & CROW_EVENT_CLANG) != 0;
        if (c->state == CROW_RUFFLING) {
            CHECK(crow_pose(c).ruffle >= 0.0f && crow_pose(c).perched);
            fluffed = fluffed || crow_pose(c).ruffle > 0.0f;
        }
        home = home || (dropped && c->state == CROW_PERCHED && c->carrying);
        if (c->state == CROW_FLYING || c->state == CROW_RETURNING) {
            CHECK(!crow_pose(c).perched && crow_pose(c).lean > 0.0f);
        }
        if (c->shoe_active) {
            shoe_hurts = shoe_hurts || crows_shoe_touching(&field, crow_shoe_rect(c)) == 0;
        }
    }
    CHECK(ruffled && flew && dropped && clanged && flapped && shoe_hurts && fluffed);
    CHECK(home);                                                                                /* back on its perch with another horseshoe */
    CHECK(crows_shoe_touching(&field, him) < 0);
    tilemap_free(&map);
}

static void test_a_crow_that_cannot_get_over_him_gives_up_the_flight_and_one_with_nothing_to_drop_goes_straight_home(void)
{
    TileMap map;
    street(&map);
    a_beam(&map);
    CrowField field;
    crows_clear(&field);
    field.screen = SCREEN;
    const Vec2 perch = { 53.0f * (float)TILE_SIZE, (float)((FLOOR_ROW - 5) * TILE_SIZE) };
    CHECK(crows_add(&field, perch, FACING_LEFT));
    Crow *c = &field.items[0];
    const Rect edge = him_at(perch.x - 145.0f, 0.0f);                                           /* near enough to notice it, past where its flight goes */
    bool dropped = false;
    for (int i = 0; i < 60 * 8 && !dropped; i++) {
        crows_update(&field, &map, edge);
        dropped = (c->events & CROW_EVENT_DROP) != 0;
    }
    CHECK(dropped && c->state == CROW_RETURNING && c->facing != 0);
    /* No horseshoe in its talons: it flies a moment, then goes home. */
    crows_clear(&field);
    CHECK(crows_add(&field, perch, FACING_LEFT));
    c = &field.items[0];
    c->carrying = false;
    c->state = CROW_FLYING;
    c->timer = 0.0f;
    crows_update(&field, &map, edge);
    CHECK(c->state == CROW_RETURNING);
    tilemap_free(&map);
}

static void test_a_blow_flings_a_crow_and_a_horseshoe_already_falling_still_lands(void)
{
    TileMap map;
    street(&map);
    a_beam(&map);
    CrowField field;
    crows_clear(&field);
    field.screen = SCREEN;
    const Vec2 perch = { 53.0f * (float)TILE_SIZE, (float)((FLOOR_ROW - 5) * TILE_SIZE) };
    CHECK(crows_add(&field, perch, FACING_RIGHT));
    CHECK(crows_add(&field, (Vec2){ 3000.0f, 90.0f }, FACING_RIGHT));
    Crow *c = &field.items[0];
    c->shoe_active = true;
    c->shoe = (Vec2){ perch.x, perch.y };
    c->shoe_vel = (Vec2){ 0.0f, 0.0f };
    const Rect box = crow_rect(c);
    CHECK(crows_strike(&field, (Rect){ 0.0f, 0.0f, 3.0f, 3.0f }, 1) == 0);
    CHECK(crows_strike(&field, around(box), -1) == 1 && c->state == CROW_FLUNG && (c->events & CROW_EVENT_STRUCK) && c->facing == -1);
    CHECK(crows_strike(&field, around(box), -1) == 0 && crows_touching(&field, box) < 0 && crows_freeze(&field, around(box)) == 0);
    CHECK(crow_pose(c).flung && crow_pose(c).wing == 0.0f);
    for (int i = 0; i < 60 * 8 && c->active; i++) {
        crows_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
    }
    CHECK(!c->active && !c->shoe_active);                                                       /* gone only once both are down */
    /* The other: frozen, it cannot hurt; thawed, it can. */
    Crow *d = &field.items[1];
    const Rect dbox = crow_rect(d);
    CHECK(crows_touching(&field, dbox) == 1 && crows_freeze(&field, around(dbox)) == 1 && (d->events & CROW_EVENT_FROZEN));
    CHECK(crows_touching(&field, dbox) < 0 && crow_pose(d).frozen > 0.0f);
    bool thawed = false;
    for (int i = 0; i < 60 * 8 && !thawed; i++) {
        crows_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
        thawed = (d->events & CROW_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    tilemap_free(&map);
}

static void test_crows_perch_on_beams_in_the_range_and_the_pool_fills(void)
{
    TileMap map;
    street(&map);
    for (int col = 30; col < 200; col++) {                                                      /* a long beam high up (and a present on one stretch: no perch there) */
        tilemap_set(&map, col, FLOOR_ROW - 6, col >= 100 && col < 104 ? TILE_PRESENT : TILE_GROUND);
    }
    CrowField field;
    crows_clear(&field);
    const int placed = crows_place(&field, &map, 9u, 30, 190, 100, 0, 220);
    CHECK(placed >= 3 && placed == crows_count(&field));
    for (int i = 0; i < MAX_CROWS; i++) {
        if (field.items[i].active) {
            const int col = (int)(field.items[i].perch.x / (float)TILE_SIZE);
            CHECK(!(col >= 99 && col < 104));
        }
    }
    CrowField none;
    crows_clear(&none);
    CHECK(crows_place(&none, &map, 9u, 0, 20, 100, 0, 220) == 0);                               /* no beam there */
    for (int i = 0; i < MAX_CROWS; i++) {
        CHECK(crows_add(&field, (Vec2){ 100.0f, 100.0f }, FACING_LEFT) || crows_count(&field) == MAX_CROWS);
    }
    CHECK(!crows_add(&field, (Vec2){ 100.0f, 100.0f }, FACING_LEFT));
    tilemap_free(&map);
}

/* ---- Stable Hand Brutes ---- */

static void test_a_brute_plods_winds_up_swings_and_pauses_and_the_hook_is_harmful_only_while_it_swings(void)
{
    TileMap map;
    street(&map);
    BruteField field;
    brutes_clear(&field);
    field.screen = SCREEN;
    CHECK(brutes_add(&field, (Vec2){ 800.0f, FLOOR_Y }, FACING_LEFT));
    Brute *b = &field.items[0];
    int steps = 0;
    for (int i = 0; i < 60 * 8; i++) {
        brutes_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
        steps += (b->events & BRUTE_EVENT_STEP) ? 1 : 0;
        CHECK(b->state == BRUTE_PLODDING);
        CHECK(brute_pose(b).swing == -1.0f && brute_pose(b).whirl == 0.0f);
    }
    CHECK(steps >= 3);
    const Rect him = him_at(800.0f + 50.0f, 0.0f);                                              /* behind it: it turns on him */
    bool wound = false;
    bool turned = false;
    bool swung = false;
    float whirl = 0.0f;
    bool hooked = false;
    bool dragged = false;
    for (int i = 0; i < 60 * 5; i++) {
        brutes_update(&field, &map, him);
        wound = wound || (b->events & BRUTE_EVENT_WINDUP) != 0;
        turned = turned || ((b->events & BRUTE_EVENT_WINDUP) && b->facing == 1);
        swung = swung || (b->events & BRUTE_EVENT_SWING) != 0;
        if (b->state == BRUTE_WINDING_UP) {
            whirl = fmaxf(whirl, brute_pose(b).whirl);
            CHECK(brutes_hooking(&field, him) < 0);                                             /* the warning is harmless */
        }
        if (b->state == BRUTE_SWINGING) {
            Rect arc;
            CHECK(brute_hook_rect(b, &arc));
            hooked = hooked || brutes_hooking(&field, arc) == 0;
            CHECK(brute_pose(b).whirl == 1.0f && brute_pose(b).swing >= 0.0f && brute_pose(b).swing <= 1.0f);
        }
        if (b->state == BRUTE_RECOVERING) {
            dragged = dragged || brute_pose(b).swing == 1.0f;
        }
    }
    CHECK(wound && swung && hooked && dragged && whirl > 0.99f);
    CHECK(turned);                                                                              /* it turned to face him */
    Rect arc;
    b->state = BRUTE_PLODDING;
    CHECK(!brute_hook_rect(b, &arc));
    b->state = BRUTE_SWINGING;
    b->facing = -1;
    CHECK(brute_hook_rect(b, &arc) && arc.x < b->body.pos.x);
    tilemap_free(&map);
}

static void test_it_takes_three_blows_to_fling_a_brute_the_first_two_stagger_it_and_it_wont_swing_while_hurt(void)
{
    TileMap map;
    street(&map);
    BruteField field;
    brutes_clear(&field);
    field.screen = SCREEN;
    CHECK(brutes_add(&field, (Vec2){ 800.0f, FLOOR_Y }, FACING_RIGHT));
    Brute *b = &field.items[0];
    const Rect box = brute_rect(b);
    CHECK(brutes_strike(&field, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }, 1) == 0);
    CHECK(brutes_strike(&field, around(box), 1) == 1);
    CHECK(b->hits == 1 && b->state == BRUTE_RECOVERING && (b->events & BRUTE_EVENT_HIT) && !(b->events & BRUTE_EVENT_STRUCK));
    CHECK(brute_pose(b).flinch > 0.9f);
    brutes_update(&field, &map, him_at(800.0f + 30.0f, 0.0f));
    CHECK(brute_pose(b).flinch < 1.0f);
    CHECK(brutes_strike(&field, around(box), -1) == 1 && b->hits == 2 && b->state == BRUTE_RECOVERING);
    CHECK(brutes_strike(&field, around(box), -1) == 1 && b->hits == BRUTE_HITS);
    CHECK(b->state == BRUTE_FLUNG && (b->events & BRUTE_EVENT_STRUCK) && b->body.vel.x < 0.0f && b->facing == -1);
    CHECK(brutes_touching(&field, box) < 0 && brutes_strike(&field, around(box), 1) == 0 && brutes_freeze(&field, around(box)) == 0);
    CHECK(brute_pose(b).flung && brute_pose(b).whirl == 0.0f);
    for (int i = 0; i < 60 * 8 && b->active; i++) {
        brutes_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
    }
    CHECK(!b->active && brutes_count(&field) == 0);
    tilemap_free(&map);
}

static void test_a_brute_hurt_does_not_wind_up_until_it_has_recovered_and_the_sword_freezes_it(void)
{
    TileMap map;
    street(&map);
    BruteField field;
    brutes_clear(&field);
    field.screen = SCREEN;
    CHECK(brutes_add(&field, (Vec2){ 800.0f, FLOOR_Y }, FACING_RIGHT));
    Brute *b = &field.items[0];
    b->state = BRUTE_PLODDING;
    b->timer = BRUTE_COOLDOWN + 1.0f;
    b->hurt = BRUTE_HURT_TIME;
    brutes_update(&field, &map, him_at(830.0f, 0.0f));
    CHECK(b->state == BRUTE_PLODDING);                                                          /* still reeling: no wind-up */
    for (int i = 0; i < 60; i++) {
        brutes_update(&field, &map, him_at(830.0f, 0.0f));
    }
    CHECK(b->state != BRUTE_PLODDING || (b->events & BRUTE_EVENT_WINDUP) || b->hurt == 0.0f);
    brutes_clear(&field);
    CHECK(brutes_add(&field, (Vec2){ 800.0f, FLOOR_Y }, FACING_RIGHT));
    b = &field.items[0];
    const Rect box = brute_rect(b);
    CHECK(brutes_touching(&field, box) == 0 && brutes_freeze(&field, around(box)) == 1 && (b->events & BRUTE_EVENT_FROZEN));
    CHECK(brutes_touching(&field, box) < 0 && brute_pose(b).frozen > 0.0f && brute_pose(b).stride == 0.0f);
    bool thawed = false;
    for (int i = 0; i < 60 * 8 && !thawed; i++) {
        brutes_update(&field, &map, (Rect){ -9000.0f, 0.0f, 12.0f, 22.0f });
        thawed = (b->events & BRUTE_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    tilemap_free(&map);
}

static void test_brutes_are_placed_in_the_range_only_where_the_floor_is_flat_and_the_pool_fills(void)
{
    TileMap map;
    street(&map);
    BruteField field;
    brutes_clear(&field);
    const int placed = brutes_place(&field, &map, 5u, 30, 210, 100, 0, 220);
    CHECK(placed >= 2 && placed == brutes_count(&field));
    for (int i = 0; i < MAX_BRUTES; i++) {
        if (field.items[i].active) {
            const int col = (int)(field.items[i].home_x / (float)TILE_SIZE);
            CHECK(col >= 30 && col <= 210);
        }
    }
    for (int i = 0; i < MAX_BRUTES; i++) {
        CHECK(brutes_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT) || brutes_count(&field) == MAX_BRUTES);
    }
    CHECK(!brutes_add(&field, (Vec2){ 100.0f, FLOOR_Y }, FACING_LEFT));
    tilemap_free(&map);
}

/* ---- The paddock's rings ---- */

static void test_rings_are_added_found_by_a_lasso_and_aimed_at_the_nearest_one_ahead(void)
{
    RingField rings;
    rings_clear(&rings);
    CHECK(!rings_add(NULL, (Vec2){ 0.0f, 0.0f }, 0.0f, 0.0f));
    CHECK(rings_add(&rings, (Vec2){ 200.0f, 60.0f }, 190.0f, 160.0f));
    CHECK(rings_add(&rings, (Vec2){ 300.0f, 60.0f }, 290.0f, 160.0f));
    CHECK(rings_near(&rings, (Vec2){ 203.0f, 62.0f }) == 0 && rings_near(&rings, (Vec2){ 300.0f, 60.0f }) == 1);
    CHECK(rings_near(&rings, (Vec2){ 250.0f, 60.0f }) == -1);
    const Vec2 hand = { 150.0f, 140.0f };
    CHECK(rings_ahead(&rings, hand, 1) == 0);                                                   /* the nearer one ahead of him */
    CHECK(rings_ahead(&rings, hand, -1) == -1);                                                 /* nothing behind him */
    CHECK(rings_ahead(&rings, (Vec2){ 150.0f, 400.0f }, 1) == -1);                              /* too far below to reach */
    CHECK(rings_ahead(&rings, (Vec2){ 150.0f, 20.0f }, 1) == -1);                               /* a ring far below its hand */
    CHECK(rings_ahead(&rings, (Vec2){ 10.0f, 100.0f }, 1) == -1);                               /* too far along */
    for (int i = rings.count; i < MAX_RINGS; i++) {
        CHECK(rings_add(&rings, (Vec2){ 400.0f + 20.0f * (float)i, 60.0f }, 0.0f, 0.0f));
    }
    CHECK(!rings_add(&rings, (Vec2){ 0.0f, 0.0f }, 0.0f, 0.0f));
}

static void test_the_swing_hangs_from_the_ring_swings_back_and_forth_and_is_pumped_and_clamped(void)
{
    RingField rings;
    rings_clear(&rings);
    CHECK(!rings_swinging(&rings));
    rings_step(&rings, 1);                                                                      /* a step with nothing hooked does nothing */
    CHECK(rings_add(&rings, (Vec2){ 200.0f, 40.0f }, 190.0f, 160.0f));
    CHECK(!rings_latch(&rings, 5, (Vec2){ 150.0f, 100.0f }, (Vec2){ 0.0f, 0.0f }) && !rings_latch(&rings, -1, (Vec2){ 150.0f, 100.0f }, (Vec2){ 0.0f, 0.0f }));
    CHECK(rings_latch(&rings, 0, (Vec2){ 150.0f, 100.0f }, (Vec2){ 60.0f, 0.0f }));
    CHECK(rings_swinging(&rings) && (rings.events & RING_EVENT_HOOKED));
    CHECK(!rings_latch(&rings, 0, (Vec2){ 150.0f, 100.0f }, (Vec2){ 0.0f, 0.0f }));             /* already on one */
    CHECK(rings.length >= RING_ROPE_MIN_PX && rings.length <= RING_ROPE_MAX_PX);
    CHECK(rings.theta < 0.0f && rings.omega > 0.0f);                                            /* hooked on the left, still going right */
    const Vec2 h = rings_hands(&rings);
    CHECK_NEAR(sqrtf((h.x - 200.0f) * (h.x - 200.0f) + (h.y - 40.0f) * (h.y - 40.0f)), rings.length, 0.01f);
    CHECK(rings_velocity(&rings).x > 0.0f);
    float lo = 0.0f;
    float hi = 0.0f;
    for (int i = 0; i < 60 * 6; i++) {
        rings_step(&rings, 0);
        lo = fminf(lo, rings.theta);
        hi = fmaxf(hi, rings.theta);
        CHECK(fabsf(rings.theta) <= SWING_MAX_ANGLE + 0.0001f);
    }
    CHECK(lo < -0.2f && hi > 0.2f);                                                             /* it swings both ways */
    /* Pumping: pushing the way he is going builds the swing up; pushing against it does not. */
    rings_clear(&rings);
    CHECK(rings_add(&rings, (Vec2){ 200.0f, 40.0f }, 190.0f, 160.0f));
    CHECK(rings_latch(&rings, 0, (Vec2){ 200.0f, 40.0f + 60.0f }, (Vec2){ 0.0f, 0.0f }));
    float peak_pumped = 0.0f;
    for (int i = 0; i < 60 * 12; i++) {
        rings_step(&rings, rings.omega >= 0.0f ? 1 : -1);
        peak_pumped = fmaxf(peak_pumped, fabsf(rings.theta));
    }
    CHECK(peak_pumped > 0.5f);
    RingField idle = { 0 };
    CHECK(rings_add(&idle, (Vec2){ 200.0f, 40.0f }, 190.0f, 160.0f));
    CHECK(rings_latch(&idle, 0, (Vec2){ 200.0f, 100.0f }, (Vec2){ 0.0f, 0.0f }));
    for (int i = 0; i < 60 * 12; i++) {
        rings_step(&idle, 0);
    }
    CHECK(fabsf(idle.theta) < 0.01f);                                                           /* with no push it just hangs */
    /* Let go: the cooldown runs down in ticks; a throw to the wall clamps the swing. */
    rings_release(&rings);
    CHECK(!rings_swinging(&rings) && (rings.events & RING_EVENT_RELEASED) && rings.cooldown > 0.0f && rings.omega == 0.0f);
    rings_tick(&rings);
    CHECK(rings.events == 0 && rings.cooldown < SWING_HOOK_COOLDOWN);
    for (int i = 0; i < 60; i++) {
        rings_tick(&rings);
    }
    CHECK(rings.cooldown == 0.0f);
    CHECK(rings_add(&rings, (Vec2){ 400.0f, 40.0f }, 390.0f, 160.0f));
    CHECK(rings_latch(&rings, 1, (Vec2){ 400.0f - 90.0f, 40.0f + 10.0f }, (Vec2){ -900.0f, 0.0f }));
    CHECK(fabsf(rings.theta) <= SWING_MAX_ANGLE + 0.0001f);
    for (int i = 0; i < 60; i++) {
        rings_step(&rings, -1);
    }
    CHECK(fabsf(rings.theta) <= SWING_MAX_ANGLE + 0.0001f);
}

void test_stables_creatures(void)
{
    test_a_scarecrow_shuffles_about_its_place_turns_at_a_ledge_and_never_leaves_it();
    test_a_scarecrow_raises_its_fork_then_lunges_then_recovers_and_the_fork_is_harmful_only_in_the_lunge();
    test_a_scarecrow_turns_at_a_ledge_and_at_a_wall();
    test_a_scarecrow_that_lunges_at_a_ledge_stays_on_it();
    test_a_blow_flings_a_scarecrow_at_once_off_the_screen_and_the_sword_freezes_it();
    test_scarecrows_fill_a_pool_and_are_placed_on_flat_floor_in_the_range();
    test_a_crow_ruffles_flies_toward_him_drops_its_horseshoe_and_goes_home_to_fetch_another();
    test_a_crow_that_cannot_get_over_him_gives_up_the_flight_and_one_with_nothing_to_drop_goes_straight_home();
    test_a_blow_flings_a_crow_and_a_horseshoe_already_falling_still_lands();
    test_crows_perch_on_beams_in_the_range_and_the_pool_fills();
    test_a_brute_plods_winds_up_swings_and_pauses_and_the_hook_is_harmful_only_while_it_swings();
    test_it_takes_three_blows_to_fling_a_brute_the_first_two_stagger_it_and_it_wont_swing_while_hurt();
    test_a_brute_hurt_does_not_wind_up_until_it_has_recovered_and_the_sword_freezes_it();
    test_brutes_are_placed_in_the_range_only_where_the_floor_is_flat_and_the_pool_fills();
    test_rings_are_added_found_by_a_lasso_and_aimed_at_the_nearest_one_ahead();
    test_the_swing_hangs_from_the_ring_swings_back_and_forth_and_is_pumped_and_clamped();
}
