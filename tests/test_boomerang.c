#include <math.h>
#include <string.h>

#include "items/boomerang.h"
#include "core/config.h"
#include "world/game.h"
#include "core/input.h"
#include "world/levelgen.h"
#include "sound/sfx.h"
#include "test.h"
#include "core/tuning.h"

#define VIEW_W 480
#define SEEDS 24
#define GROUND_ROW (SCREEN_H / TILE_SIZE - 2)

/* ---- The curve -------------------------------------------------------------- */

static void test_the_curve_is_a_slanted_ellipse(void)
{
    const Vec2 start = boomerang_curve(0.0f, 1);
    CHECK_NEAR(start.x, 0.0, 0.001);
    CHECK_NEAR(start.y, 0.0, 0.001);
    const Vec2 end = boomerang_curve(1.0f, 1);
    CHECK_NEAR(end.x, 0.0, 0.01);
    CHECK_NEAR(end.y, 0.0, 0.01);

    /* The far end, at the half way mark, is exactly a snowball's range out. */
    const Vec2 far = boomerang_curve(0.5f, 1);
    CHECK_NEAR(far.x, BOOMERANG_RANGE, 0.01);
    CHECK_NEAR(BOOMERANG_RANGE, SNOWBALL_SPEED * SNOWBALL_FLIGHT_TIME, 0.001);

    /* It never goes further than that, nor behind him. */
    float widest = 0.0f;
    float highest = 0.0f;
    for (int i = 0; i <= 200; i++) {
        const Vec2 at = boomerang_curve((float)i / 200.0f, 1);
        widest = fmaxf(widest, at.x);
        highest = fminf(highest, at.y);
        CHECK(at.x >= -0.01f);
        CHECK(at.y <= 0.01f);
    }
    CHECK_NEAR(widest, BOOMERANG_RANGE, 0.5);
    CHECK_NEAR(highest, -BOOMERANG_LIFT, 3.0);

    /* Straight ahead at first (barely rising), the rise coming late... */
    CHECK(fabsf(boomerang_curve(0.2f, 1).y) < 0.3f * BOOMERANG_LIFT);
    CHECK(boomerang_curve(0.2f, 1).x > 0.5f * BOOMERANG_RANGE);
    /* ...so the way back, at the same distance out, rides higher than the way out. */
    for (int i = 1; i < 10; i++) {
        const float u = 0.05f * (float)i;               /* going out, up to u = 0.45 */
        const Vec2 out = boomerang_curve(u, 1);
        const Vec2 back = boomerang_curve(1.0f - u, 1);
        CHECK_NEAR(out.x, back.x, 0.01);
        CHECK(back.y < out.y);
    }

    /* Thrown the other way it is the mirror image. */
    for (int i = 0; i <= 20; i++) {
        const float u = (float)i / 20.0f;
        const Vec2 right = boomerang_curve(u, 1);
        const Vec2 left = boomerang_curve(u, -1);
        CHECK_NEAR(left.x, -right.x, 0.001);
        CHECK_NEAR(left.y, right.y, 0.001);
    }
}

/* ---- Where it stands in a level -------------------------------------------- */

/* Checks the one boomerang of `level`: between 10% and 30% of the way, on a
 * stone of a snowman's platform, a stone or two from that snowman. */
static void check_boomerang_beside_a_snowman(const Level *level)
{
    const BoomerangPickup *item = &level->boomerang;
    CHECK(item->active);
    const float length = (float)(level->map.cols * TILE_SIZE);
    CHECK(item->base.x >= length * BOOMERANG_FIRST_SHARE - (float)TILE_SIZE);
    CHECK(item->base.x <= length * BOOMERANG_LAST_SHARE + (float)(3 * TILE_SIZE));

    /* It is stuck in a brick, with open air above. */
    const int col = (int)(item->base.x / (float)TILE_SIZE);
    const int row = (int)(item->base.y / (float)TILE_SIZE);
    CHECK(tilemap_get(&level->map, col, row) == TILE_BRICK);
    for (int up = 1; up <= 3; up++) {
        CHECK(tilemap_get(&level->map, col, row - up) == TILE_EMPTY);
    }
    CHECK(fabsf(item->tilt) <= BOOMERANG_MAX_TILT_DEGREES + 0.001f);

    /* A snowman stands on the same platform, close by (and not on top of it). */
    bool beside = false;
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        const Snowman *sm = &level->snowmen.items[i];
        if (!sm->active) {
            continue;
        }
        const float dx = fabsf(sm->base.x - item->base.x);
        if (fabsf(sm->base.y - 1.0f - item->base.y) < 0.01f &&
            dx >= (float)TILE_SIZE - 3.0f &&
            dx <= (float)(BOOMERANG_BESIDE_COLS * TILE_SIZE) + 3.0f) {
            beside = true;
        }
    }
    CHECK(beside);
}

static void test_every_level_has_one_beside_a_snowman(void)
{
    static const float k_difficulty[3] = { 0.0f, 0.5f, 1.0f };
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        for (int d = 0; d < 3; d++) {
            Level level;
            LevelParams params = level_params_for_difficulty(k_difficulty[d]);
            CHECK(level_generate(&level, &params, seed));
            check_boomerang_beside_a_snowman(&level);

            /* The same seed puts it in the same place. */
            Level again;
            CHECK(level_generate(&again, &params, seed));
            CHECK_NEAR(again.boomerang.base.x, level.boomerang.base.x, 0.0001);
            CHECK(again.boomerang.flipped == level.boomerang.flipped);
            level_free(&again);
            level_free(&level);
        }
    }
}

/* Chance may give no snowman between 10% and 30%: a terrace is built for it. */
static void test_a_terrace_is_added_when_chance_gave_no_snowman(void)
{
    for (uint32_t seed = 1; seed <= 60; seed++) {
        Level level;
        LevelParams params = level_params_for_difficulty(0.5f);
        params.terrace_percent = 1;
        CHECK(level_generate(&level, &params, seed));
        check_boomerang_beside_a_snowman(&level);
        level_free(&level);
    }
}

/* With terraces switched off there are no snowmen: it is stuck in the snow. */
static void test_without_terraces_it_is_stuck_in_the_snow(void)
{
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level;
        LevelParams params = level_params_for_difficulty(0.5f);
        params.terrace_percent = 0;
        CHECK(level_generate(&level, &params, seed));
        CHECK(level.boomerang.active);
        const float length = (float)(level.map.cols * TILE_SIZE);
        CHECK(level.boomerang.base.x >= length * BOOMERANG_FIRST_SHARE);
        CHECK(level.boomerang.base.x <= length * BOOMERANG_LAST_SHARE + (float)TILE_SIZE);
        const int col = (int)(level.boomerang.base.x / (float)TILE_SIZE);
        const int row = (int)(level.boomerang.base.y / (float)TILE_SIZE);
        CHECK(tilemap_get(&level.map, col, row) == TILE_GROUND);
        level_free(&level);
    }
}

static void test_it_is_not_always_in_the_same_place(void)
{
    float first = -1.0f;
    bool differs = false;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level;
        const LevelParams params = level_params_for_difficulty(0.5f);
        CHECK(level_generate(&level, &params, seed));
        if (first < 0.0f) {
            first = level.boomerang.base.x;
        } else if (fabsf(level.boomerang.base.x - first) > (float)TILE_SIZE) {
            differs = true;
        }
        level_free(&level);
    }
    CHECK(differs);
}

static void test_placing_it_needs_a_flat_snowy_spot(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, SCREEN_H / TILE_SIZE));
    BoomerangPickup item;
    /* No ground at all: nowhere to stick it. */
    CHECK(!boomerang_pickup_place(&item, &map, 5, 10, 30));
    CHECK(!item.active);
    CHECK(!boomerang_pickup_place(&item, &map, 5, 30, 10));     /* an empty range */

    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, GROUND_ROW, TILE_GROUND);
        tilemap_set(&map, col, GROUND_ROW + 1, TILE_GROUND);
    }
    CHECK(boomerang_pickup_place(&item, &map, 5, 10, 30));
    CHECK(item.active);
    CHECK_NEAR(item.base.y, GROUND_ROW * TILE_SIZE, 0.001);
    CHECK(item.base.x >= 10.0f * TILE_SIZE && item.base.x < 31.0f * TILE_SIZE);
    tilemap_free(&map);
}

static void test_placing_it_beside_a_given_snowman(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, SCREEN_H / TILE_SIZE));
    SnowmanField snowmen;
    snowmen_clear(&snowmen);
    const int row = 8;
    for (int col = 20; col < 28; col++) {
        tilemap_set(&map, col, row, col == 22 ? TILE_PRESENT : TILE_BRICK);
    }
    tilemap_set(&map, 24, row, TILE_BRICK);
    CHECK(snowmen_add(&snowmen, (Vec2){ 24.5f * TILE_SIZE, (float)(row * TILE_SIZE) + 1.0f },
                      false, 0, 0, 50, 50, 50));

    BoomerangPickup item;
    /* Out of range: no snowman there. */
    CHECK(!boomerang_pickup_place_by_snowman(&item, &map, &snowmen, 3, 40, 50));
    CHECK(!item.active);
    CHECK(boomerang_pickup_place_by_snowman(&item, &map, &snowmen, 3, 10, 30));
    CHECK(item.active);
    const int col = (int)(item.base.x / (float)TILE_SIZE);
    CHECK(col == 22 || col == 26);                  /* two tiles to one side */
    CHECK(tilemap_get(&map, col, row) == TILE_BRICK);       /* a present is made a brick */
    CHECK_NEAR(item.base.y, row * TILE_SIZE, 0.001);

    /* No room two tiles away (a ladder, say): one tile away then. */
    tilemap_set(&map, 22, row - 1, TILE_LADDER);
    tilemap_set(&map, 26, row - 2, TILE_BRICK);
    CHECK(boomerang_pickup_place_by_snowman(&item, &map, &snowmen, 3, 10, 30));
    const int near_col = (int)(item.base.x / (float)TILE_SIZE);
    CHECK(near_col == 23 || near_col == 25);

    /* No stone beside it at all: nowhere. */
    tilemap_set(&map, 23, row, TILE_EMPTY);
    tilemap_set(&map, 25, row, TILE_EMPTY);
    CHECK(!boomerang_pickup_place_by_snowman(&item, &map, &snowmen, 3, 10, 30));
    tilemap_free(&map);
}

static void test_standing_in_front_of_it(void)
{
    BoomerangPickup item;
    boomerang_pickup_set(&item, (Vec2){ 100.0f, 192.0f }, true, 40.0f);
    CHECK(item.active);
    CHECK(fabsf(item.tilt) <= BOOMERANG_MAX_TILT_DEGREES + 0.001f);   /* clamped */

    const Rect on_it = { 94.0f, 170.0f, 12.0f, 22.0f };
    CHECK(boomerang_pickup_touching(&item, on_it));
    const Rect beside = { 40.0f, 170.0f, 12.0f, 22.0f };
    CHECK(!boomerang_pickup_touching(&item, beside));
    const Rect above = { 94.0f, 100.0f, 12.0f, 22.0f };
    CHECK(!boomerang_pickup_touching(&item, above));
    item.active = false;
    CHECK(!boomerang_pickup_touching(&item, on_it));
}

/* ---- In a game -------------------------------------------------------------- */

typedef struct Rig {
    Game game;
    Sfx sfx;
    Input input;
    int events_seen;        /* every BOOMERANG_EVENT_* bit seen since the last reset */
    int throws_heard;
    int catches_heard;
    int pickups_heard;
} Rig;

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    rig->events_seen |= rig->game.player.boomerang.events;
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->throws_heard += rig->sfx.events[i].sound == SOUND_BOOMERANG_THROW;
        rig->catches_heard += rig->sfx.events[i].sound == SOUND_BOOMERANG_CATCH;
        rig->pickups_heard += rig->sfx.events[i].sound == SOUND_PICKUP;
    }
}

static void rig_ticks(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        rig_tick(rig, buttons);
    }
}

/* The test room with its blocks cleared away: open snow to throw across. */
static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_test_room(&rig->game, VIEW_W));
    sfx_init(&rig->sfx, 1);
    for (int col = 0; col < rig->game.map.cols; col++) {
        for (int row = 0; row < GROUND_ROW; row++) {
            tilemap_set(&rig->game.map, col, row, TILE_EMPTY);
        }
    }
    rig_ticks(rig, 0, 30);
    CHECK(rig->game.player.on_ground);
}

static void put_bernie(Rig *rig, float x)
{
    rig->game.player.body.pos.x = x;
    rig_ticks(rig, 0, 4);
}

/* He ducks in front of the boomerang and has it. */
static void take_it(Rig *rig)
{
    put_bernie(rig, rig->game.boomerang_item.base.x - 6.0f);
    rig_ticks(rig, BUTTON_DOWN, 4);
    rig_ticks(rig, 0, 20);
}

static float body_x(const Rig *rig)
{
    return rig->game.player.body.pos.x + rig->game.player.body.size.x / 2.0f;
}

static void test_ducking_in_front_of_it_takes_it(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(rig.game.boomerang_item.active);
    CHECK(!rig.game.player.has_boomerang);

    /* Standing there is nothing; walking past, nothing; ducking elsewhere, nothing. */
    put_bernie(&rig, rig.game.boomerang_item.base.x - 6.0f);
    rig_ticks(&rig, 0, 10);
    CHECK(rig.game.boomerang_item.active);
    put_bernie(&rig, rig.game.boomerang_item.base.x - 60.0f);
    rig_ticks(&rig, BUTTON_DOWN, 10);
    CHECK(!rig.game.player.has_boomerang);

    take_it(&rig);
    CHECK(rig.game.player.has_boomerang);
    CHECK(player_boomerang_in_hand(&rig.game.player));
    CHECK(!rig.game.boomerang_item.active);
    CHECK(rig.pickups_heard == 1);              /* the same chime as any pickup */
    game_free(&rig.game);
}

/* Throws it from `x` (facing right) and runs the flight until it is caught. */
typedef struct Flight {
    float origin_x, origin_y;       /* where it left his hand */
    float farthest;                 /* furthest it got from the origin along x */
    float highest_out, highest_back;/* its y (smallest) on each half, from the origin */
    int ticks;                      /* from the press to the catch */
    bool caught;
} Flight;

static Flight fly(Rig *rig, uint32_t held_while_flying, int give_up_ticks)
{
    Flight flight = { 0 };
    bool launched = false;
    rig_tick(rig, BUTTON_SNOW);
    for (int i = 0; i < give_up_ticks; i++) {
        rig_tick(rig, launched ? held_while_flying : 0);
        flight.ticks++;
        const Boomerang *boom = &rig->game.player.boomerang;
        if (boom->flying && !launched) {
            launched = true;
            flight.origin_x = boom->origin.x;
            flight.origin_y = boom->origin.y;
        }
        if (boom->flying) {
            flight.farthest = fmaxf(flight.farthest, boom->pos.x - flight.origin_x);
            const float rise = boom->pos.y - flight.origin_y;
            if (boom->u < 0.5f) {
                flight.highest_out = fminf(flight.highest_out, rise);
            } else {
                flight.highest_back = fminf(flight.highest_back, rise);
            }
        }
        if (launched && !boom->flying) {
            flight.caught = true;
            break;
        }
    }
    return flight;
}

static void test_shift_throws_it_out_and_it_comes_back_to_his_hand(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    const float x = body_x(&rig);
    CHECK(rig.game.player.facing == FACING_RIGHT);

    const Flight flight = fly(&rig, 0, 200);
    CHECK(flight.caught);
    CHECK((rig.events_seen & BOOMERANG_EVENT_LAUNCHED) != 0);
    CHECK((rig.events_seen & BOOMERANG_EVENT_TURNED) != 0);
    CHECK((rig.events_seen & BOOMERANG_EVENT_CAUGHT) != 0);
    CHECK(flight.origin_x > x);                         /* it left from in front of him */

    /* The same distance as a thrown candy cane, and then home. */
    CHECK_NEAR(flight.farthest, BOOMERANG_RANGE, 10.0);
    CHECK(flight.highest_back < flight.highest_out - 4.0f);     /* the way back is higher */
    CHECK_NEAR((float)flight.ticks * TICK_DT,
               PLAYER_BOOM_RELEASE + BOOMERANG_FLIGHT_TIME, 0.45);
    CHECK(rig.game.player.has_boomerang);
    CHECK(player_boomerang_in_hand(&rig.game.player));
    CHECK(rig.throws_heard == 1);
    CHECK(rig.catches_heard == 1);
    game_free(&rig.game);
}

/* ---- Swapping what is in his hand ---------------------------------------------- */

/* He takes the cane that stands in the room as a sword (and lets go of Down). */
static void take_the_cane(Rig *rig)
{
    put_bernie(rig, rig->game.canes.items[0].base.x - 6.0f);
    rig_ticks(rig, BUTTON_DOWN, 6);
    rig_ticks(rig, 0, 20);
}

static int cane_slot_standing(const Rig *rig)
{
    for (int i = 0; i < MAX_CANES; i++) {
        if (rig->game.canes.items[i].active) {
            return i;
        }
    }
    return -1;
}

static void test_swapping_a_cane_for_the_boomerang_and_back(void)
{
    Rig rig;
    rig_init(&rig);
    take_the_cane(&rig);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(canes_count(&rig.game.canes) == 0);
    CHECK(rig.pickups_heard == 1);

    /* Ducking at the boomerang: the cane is stuck in the ground where the
     * boomerang stood, and the boomerang is his. */
    const BoomerangPickup before = rig.game.boomerang_item;
    put_bernie(&rig, before.base.x - 6.0f);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_boomerang);
    CHECK(!player_has_sword(&rig.game.player));
    CHECK(!rig.game.boomerang_item.active);
    CHECK(canes_count(&rig.game.canes) == 1);
    const Cane *planted = &rig.game.canes.items[cane_slot_standing(&rig)];
    CHECK_NEAR(planted->base.x, before.base.x, 0.001);
    CHECK_NEAR(planted->base.y, before.base.y, 0.001);
    CHECK(rig.pickups_heard == 2);

    /* One act per duck: holding Down on does not swap it back and forth. */
    rig_ticks(&rig, BUTTON_DOWN, 40);
    CHECK(rig.game.player.has_boomerang);
    CHECK(canes_count(&rig.game.canes) == 1);
    CHECK(rig.pickups_heard == 2);

    /* Ducking again swaps back: the boomerang is stuck where the cane stood. */
    rig_ticks(&rig, 0, 10);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(!rig.game.player.has_boomerang);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(rig.game.boomerang_item.active);
    CHECK_NEAR(rig.game.boomerang_item.base.x, before.base.x, 0.001);
    CHECK_NEAR(rig.game.boomerang_item.base.y, before.base.y, 0.001);
    CHECK(canes_count(&rig.game.canes) == 0);
    CHECK(rig.pickups_heard == 3);
    rig_ticks(&rig, BUTTON_DOWN, 40);                   /* and it stays so */
    CHECK(player_has_sword(&rig.game.player) && rig.game.boomerang_item.active);

    /* Round and round, never losing either. */
    for (int round = 0; round < 4; round++) {
        rig_ticks(&rig, 0, 10);
        rig_ticks(&rig, BUTTON_DOWN, 6);
        const bool boomerang = rig.game.player.has_boomerang;
        CHECK(boomerang != player_has_sword(&rig.game.player));         /* exactly one */
        CHECK(boomerang == !rig.game.boomerang_item.active);
        CHECK(canes_count(&rig.game.canes) == (boomerang ? 1 : 0));
    }
    game_free(&rig.game);
}

static void test_a_cane_keeps_its_wear_through_a_swap(void)
{
    Rig rig;
    rig_init(&rig);
    take_the_cane(&rig);
    CHECK(rig.game.player.sword_hits == PLAYER_SWORD_HITS);
    rig.game.player.sword_hits = 2;                     /* worn by two swings */

    put_bernie(&rig, rig.game.boomerang_item.base.x - 6.0f);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_boomerang);
    CHECK(rig.game.canes.items[cane_slot_standing(&rig)].hits_left == 2);
    rig_ticks(&rig, 0, 10);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(rig.game.player.sword_hits == 2);             /* not a fresh cane */
    game_free(&rig.game);
}

static void test_swapping_one_cane_for_another(void)
{
    Rig rig;
    rig_init(&rig);
    const Vec2 second = { rig.game.canes.items[0].base.x + 100.0f,
                          rig.game.canes.items[0].base.y };
    CHECK(canes_add_tilted(&rig.game.canes, second, true, 5.0f));
    take_the_cane(&rig);                                /* the first */
    CHECK(canes_count(&rig.game.canes) == 1);
    rig.game.player.sword_hits = 3;

    put_bernie(&rig, second.x - 6.0f);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(rig.game.player.sword_hits == PLAYER_SWORD_HITS);     /* the second is fresh */
    CHECK(canes_count(&rig.game.canes) == 1);           /* the first stands where it was */
    const Cane *left = &rig.game.canes.items[cane_slot_standing(&rig)];
    CHECK_NEAR(left->base.x, second.x, 0.001);
    CHECK(left->hits_left == 3);
    CHECK(rig.pickups_heard == 2);                      /* both takings were heard */
    game_free(&rig.game);
}

static void test_the_boomerang_goes_down_where_a_cane_stood(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);                                      /* the boomerang is his */
    CHECK(!rig.game.boomerang_item.active);
    const Cane cane = rig.game.canes.items[0];

    put_bernie(&rig, cane.base.x - 6.0f);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(!rig.game.player.has_boomerang);
    CHECK(canes_count(&rig.game.canes) == 0);
    CHECK(rig.game.boomerang_item.active);
    CHECK_NEAR(rig.game.boomerang_item.base.x, cane.base.x, 0.001);
    CHECK_NEAR(rig.game.boomerang_item.base.y, cane.base.y, 0.001);
    CHECK(rig.pickups_heard == 2);

    /* He can pick the boomerang up again and throw it as ever. */
    rig_ticks(&rig, 0, 10);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_boomerang);
    CHECK(rig.game.canes.items[cane_slot_standing(&rig)].base.x == cane.base.x);
    rig_ticks(&rig, 0, 10);
    put_bernie(&rig, 40.0f);
    CHECK(fly(&rig, 0, 200).caught);
    game_free(&rig.game);
}

static void test_nothing_is_swapped_while_the_boomerang_is_out_or_being_thrown(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    /* The only cane stands right where he is. */
    canes_clear(&rig.game.canes);
    CHECK(canes_add(&rig.game.canes,
                    (Vec2){ body_x(&rig), (float)(GROUND_ROW * TILE_SIZE) }, false));

    rig_tick(&rig, BUTTON_SNOW);
    for (int i = 0; i < 60 && !rig.game.player.boomerang.flying; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.player.boomerang.flying);
    rig_ticks(&rig, 0, 40);                             /* the throw is over; it is far */
    CHECK(rig.game.player.boomerang.flying);
    CHECK(!rig.game.player.boom_active);
    rig_ticks(&rig, BUTTON_DOWN, 20);                   /* ducking in front of the cane */
    CHECK(rig.game.player.has_boomerang);               /* his hand is not free */
    CHECK(!player_has_sword(&rig.game.player));
    CHECK(canes_count(&rig.game.canes) == 1);
    CHECK(rig.game.player.boomerang.flying);            /* and it was not touched */

    /* Home again, a fresh duck swaps. */
    rig_ticks(&rig, 0, 140);
    CHECK(player_boomerang_in_hand(&rig.game.player));
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(rig.game.boomerang_item.active);
    game_free(&rig.game);
}

static void test_a_swap_needs_a_place_for_what_is_in_his_hand(void)
{
    /* No boomerang slot to put it in (a game with none): he keeps it. */
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    Player *player = &rig.game.player;
    const Cane cane = rig.game.canes.items[0];
    put_bernie(&rig, cane.base.x - 6.0f);
    Input input = { 0 };
    TileMap *map = &rig.game.map;
    input_update(&input, BUTTON_DOWN);
    for (int i = 0; i < 6; i++) {
        player_update(player, &input, map, &rig.game.canes, NULL, NULL, &rig.game.penguins,
                      &rig.game.projectiles, &rig.game.debris, NULL);
    }
    CHECK(player->has_boomerang);
    CHECK(!player_has_sword(player));
    CHECK(canes_count(&rig.game.canes) == 1);
    game_free(&rig.game);

    /* A full field of canes: the cane in his hand has nowhere to go, so the
     * boomerang stays where it is. */
    rig_init(&rig);
    take_the_cane(&rig);
    for (int i = 0; i < MAX_CANES; i++) {
        (void)canes_add(&rig.game.canes, (Vec2){ 5000.0f + (float)i, 192.0f }, false);
    }
    CHECK(canes_count(&rig.game.canes) == MAX_CANES);
    put_bernie(&rig, rig.game.boomerang_item.base.x - 6.0f);
    rig_ticks(&rig, BUTTON_DOWN, 10);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(!rig.game.player.has_boomerang);
    CHECK(rig.game.boomerang_item.active);
    CHECK(canes_count(&rig.game.canes) == MAX_CANES);
    game_free(&rig.game);
}

static void test_a_cane_grabbed_for_a_throw_keeps_its_wear(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.canes.items[0].hits_left = 2;
    put_bernie(&rig, rig.game.canes.items[0].base.x - 6.0f);
    /* Shift grabs it from the ground; ducking before it is thrown keeps it. */
    rig_ticks(&rig, BUTTON_SNOW, (int)((PLAYER_SNOW_SCOOP_END + 0.05f) / TICK_DT));
    CHECK(rig.game.player.cane_grabbed);
    rig_ticks(&rig, BUTTON_DOWN, 4);
    CHECK(player_has_sword(&rig.game.player));
    CHECK(rig.game.player.sword_hits == 2);
    game_free(&rig.game);
}

/* ---- Throwing in the air ----------------------------------------------------------- */

static bool is_boom_air_pose(PlayerPose pose)
{
    return pose == PLAYER_POSE_BOOM_WIND_AIR || pose == PLAYER_POSE_BOOM_SNAP_AIR ||
           pose == PLAYER_POSE_BOOM_FOLLOW_AIR;
}

static int flying_canes(const Rig *rig)
{
    int count = 0;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        count += rig->game.projectiles.items[i].state == PROJECTILE_FLYING &&
                 rig->game.projectiles.items[i].kind == PROJECTILE_CANE;
    }
    return count;
}

static void test_the_boomerang_can_be_thrown_in_mid_air(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    rig_ticks(&rig, BUTTON_RIGHT | BUTTON_JUMP, 8);
    CHECK(!rig.game.player.on_ground);

    rig_tick(&rig, BUTTON_RIGHT | BUTTON_JUMP | BUTTON_SNOW);
    const Player *player = &rig.game.player;
    CHECK(player->boom_active && player->throw_airborne);
    CHECK(is_boom_air_pose(player_pose(player)));

    /* He is not planted: he goes on moving through the throw, in the air. */
    bool saw_snap = false;
    bool launched_in_air = false;
    float fastest = 0.0f;
    for (int i = 0; i < 12; i++) {
        rig_tick(&rig, BUTTON_RIGHT | BUTTON_JUMP);
        fastest = fmaxf(fastest, player->body.vel.x);
        saw_snap = saw_snap || player_pose(player) == PLAYER_POSE_BOOM_SNAP_AIR;
        launched_in_air = launched_in_air ||
            ((rig.events_seen & BOOMERANG_EVENT_LAUNCHED) != 0 && !player->on_ground);
    }
    CHECK(fastest > 0.8f * PLAYER_MAX_SPEED);
    CHECK(rig.game.player.boomerang.flying);
    CHECK(rig.throws_heard == 1);
    CHECK(saw_snap && launched_in_air);

    /* It comes back to his hand, wherever he is by then. */
    for (int i = 0; i < 260 && rig.game.player.boomerang.flying; i++) {
        rig_tick(&rig, BUTTON_RIGHT);
    }
    CHECK(player_boomerang_in_hand(player));
    CHECK(!player->throw_airborne);
    CHECK(rig.catches_heard == 1);
    game_free(&rig.game);
}

static void test_the_boomerang_can_be_thrown_while_falling(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    rig.game.player.body.pos.y -= 60.0f;                /* dropped from a height */
    rig_tick(&rig, 0);
    CHECK(!rig.game.player.on_ground);
    CHECK(rig.game.player.body.vel.y > 0.0f);
    rig_tick(&rig, BUTTON_SNOW);
    CHECK(rig.game.player.boom_active && rig.game.player.throw_airborne);
    for (int i = 0; i < 40 && !rig.game.player.boomerang.flying; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.player.boomerang.flying);
    for (int i = 0; i < 260 && rig.game.player.boomerang.flying; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(player_boomerang_in_hand(&rig.game.player));
    game_free(&rig.game);
}

static void test_landing_in_the_middle_of_an_air_throw_does_not_plant_him(void)
{
    /* Running, then a throw begun just above the ground: he lands within it
     * and keeps running (on the ground a throw plants him dead). */
    for (int from_the_air = 0; from_the_air < 2; from_the_air++) {
        Rig rig;
        rig_init(&rig);
        take_it(&rig);
        put_bernie(&rig, 30.0f);
        rig_ticks(&rig, BUTTON_RIGHT, 40);
        CHECK(rig.game.player.body.vel.x > 0.9f * PLAYER_MAX_SPEED);
        if (from_the_air) {
            rig.game.player.body.pos.y -= 6.0f;         /* a hop above the snow */
            rig.game.player.on_ground = false;
        }
        rig_tick(&rig, BUTTON_RIGHT);
        rig_tick(&rig, BUTTON_RIGHT | BUTTON_SNOW);
        rig_ticks(&rig, BUTTON_RIGHT, 10);              /* 0.17 s into it */
        CHECK(rig.game.player.boom_active);
        if (from_the_air) {
            CHECK(rig.game.player.on_ground);           /* he has landed by now */
            CHECK(rig.game.player.body.vel.x > 0.8f * PLAYER_MAX_SPEED);
        } else {
            CHECK(rig.game.player.body.vel.x < 0.2f * PLAYER_MAX_SPEED);   /* planted */
        }
        game_free(&rig.game);
    }
}

static void test_a_cane_can_be_thrown_in_mid_air(void)
{
    Rig rig;
    rig_init(&rig);
    take_the_cane(&rig);
    put_bernie(&rig, 40.0f);
    rig_ticks(&rig, BUTTON_RIGHT | BUTTON_JUMP, 8);
    CHECK(!rig.game.player.on_ground);
    CHECK(player_has_sword(&rig.game.player));

    rig_tick(&rig, BUTTON_RIGHT | BUTTON_JUMP | BUTTON_SNOW);
    const Player *player = &rig.game.player;
    CHECK(player->snow_active && player->cane_throw && player->throw_airborne);
    CHECK(player_pose(player) == PLAYER_POSE_CANE_WIND_AIR);

    bool swing = false;
    bool follow = false;
    bool left_his_hand_in_the_air = false;
    int most_flying = 0;
    float fastest = 0.0f;
    for (int i = 0; i < 20; i++) {
        const bool had_it = player_has_sword(player);
        rig_tick(&rig, BUTTON_RIGHT | BUTTON_JUMP);
        fastest = fmaxf(fastest, player->body.vel.x);
        swing = swing || player_pose(player) == PLAYER_POSE_CANE_SWING_AIR;
        follow = follow || player_pose(player) == PLAYER_POSE_THROW_AIR;
        left_his_hand_in_the_air = left_his_hand_in_the_air ||
                                   (had_it && !player_has_sword(player) &&
                                    !player->on_ground);
        most_flying = flying_canes(&rig) > most_flying ? flying_canes(&rig) : most_flying;
    }
    CHECK(swing && follow);
    CHECK(fastest > 0.8f * PLAYER_MAX_SPEED);           /* never planted */
    CHECK(!player_has_sword(player));                   /* it has left his hand */
    CHECK(left_his_hand_in_the_air);
    CHECK(most_flying == 1);                            /* a cane flew */
    CHECK(rig.throws_heard == 0);                       /* (that is the boomerang's sound) */
    game_free(&rig.game);
}

static void test_scooping_snow_and_grabbing_still_need_the_ground(void)
{
    Rig rig;
    rig_init(&rig);
    put_bernie(&rig, 40.0f);
    rig_ticks(&rig, BUTTON_JUMP, 8);
    CHECK(!rig.game.player.on_ground);
    rig_ticks(&rig, BUTTON_SNOW, 4);                    /* nothing in his hand */
    CHECK(!rig.game.player.snow_active && !rig.game.player.boom_active);

    /* A cane planted under him is not grabbed from the air either. */
    Rig other;
    rig_init(&other);
    other.game.player.body.pos.x = other.game.canes.items[0].base.x - 6.0f;
    rig_ticks(&other, BUTTON_JUMP, 8);
    CHECK(!other.game.player.on_ground);
    rig_ticks(&other, BUTTON_SNOW, 4);
    CHECK(!other.game.player.snow_active);
    game_free(&rig.game);
    game_free(&other.game);
}

static void test_it_can_be_thrown_again_and_again(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    for (int round = 0; round < 3; round++) {
        const Flight flight = fly(&rig, 0, 200);
        CHECK(flight.caught);
        rig_ticks(&rig, 0, 40);
        CHECK(player_boomerang_in_hand(&rig.game.player));
    }
    CHECK(rig.throws_heard == 3 && rig.catches_heard == 3);
    game_free(&rig.game);
}

static void test_he_can_move_while_it_is_in_the_air_and_it_still_finds_him(void)
{
    static const uint32_t k_moves[] = {
        BUTTON_LEFT, BUTTON_RIGHT, BUTTON_RIGHT | BUTTON_JUMP, BUTTON_LEFT | BUTTON_JUMP
    };
    for (size_t m = 0; m < sizeof k_moves / sizeof k_moves[0]; m++) {
        Rig rig;
        rig_init(&rig);
        take_it(&rig);
        put_bernie(&rig, 120.0f);
        const Flight flight = fly(&rig, k_moves[m], 260);
        CHECK(flight.caught);
        CHECK(rig.game.player.has_boomerang);
        CHECK((rig.events_seen & BOOMERANG_EVENT_CAUGHT) != 0);
        game_free(&rig.game);
    }
}

static void test_it_comes_back_even_when_he_is_taken_far_away(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    rig_tick(&rig, BUTTON_SNOW);
    for (int i = 0; i < 40 && !rig.game.player.boomerang.flying; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.player.boomerang.flying);
    /* Out at the far end he is moved a whole screen away, in the middle of it. */
    for (int i = 0; i < 40 && rig.game.player.boomerang.u < 0.5f; i++) {
        rig_tick(&rig, 0);
    }
    rig.game.player.body.pos.x += 190.0f;
    int ticks = 0;
    while (rig.game.player.boomerang.flying && ticks < 200) {
        rig_tick(&rig, 0);
        ticks++;
    }
    CHECK(!rig.game.player.boomerang.flying);
    CHECK(rig.game.player.has_boomerang);
    CHECK(player_boomerang_in_hand(&rig.game.player));
    game_free(&rig.game);
}

static void test_a_present_in_its_way_is_broken_and_it_flies_on(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    const int col = (int)(body_x(&rig) / (float)TILE_SIZE) + 5;
    tilemap_set(&rig.game.map, col, GROUND_ROW - 1, TILE_PRESENT);

    const Flight flight = fly(&rig, 0, 200);
    CHECK(tilemap_get(&rig.game.map, col, GROUND_ROW - 1) == TILE_EMPTY);
    CHECK((rig.events_seen & BOOMERANG_EVENT_HIT) != 0);
    CHECK(flight.caught);
    CHECK_NEAR(flight.farthest, BOOMERANG_RANGE, 10.0);     /* not stopped by it */
    game_free(&rig.game);
}

static void test_it_knocks_a_penguin_down(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    const int index = penguins_add(&rig.game.penguins,
                                  (Vec2){ body_x(&rig) + 100.0f,
                                          (float)(GROUND_ROW * TILE_SIZE) },
                                  PENGUIN_SIZES - 1, FACING_LEFT);
    CHECK(index >= 0);
    CHECK(rig.game.penguins.items[index].state == PENGUIN_WALKING);

    bool struck = false;
    rig_tick(&rig, BUTTON_SNOW);
    for (int i = 0; i < 200 && !struck; i++) {
        rig_tick(&rig, 0);
        struck = rig.game.penguins.items[index].state == PENGUIN_FLYING;
    }
    CHECK(struck);
    CHECK((rig.events_seen & BOOMERANG_EVENT_HIT) != 0);
    game_free(&rig.game);
}

static void test_a_wall_turns_it_back_at_once(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    const int col = (int)(body_x(&rig) / (float)TILE_SIZE) + 5;
    for (int row = 0; row < GROUND_ROW; row++) {
        tilemap_set(&rig.game.map, col, row, TILE_BRICK);
    }
    const float wall_x = (float)(col * TILE_SIZE);

    const Flight flight = fly(&rig, 0, 260);
    CHECK((rig.events_seen & BOOMERANG_EVENT_CLINK) != 0);
    CHECK(flight.caught);
    CHECK(flight.origin_x + flight.farthest < wall_x + 2.0f);       /* never through it */
    CHECK(flight.farthest < BOOMERANG_RANGE - 20.0f);
    game_free(&rig.game);
}

static void test_a_snowmans_ball_bursts_on_it(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    rig_tick(&rig, BUTTON_SNOW);
    for (int i = 0; i < 40 && !rig.game.player.boomerang.flying; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.player.boomerang.flying);

    /* A ball sent at it from the far side, right where it is. */
    const Vec2 at = rig.game.player.boomerang.pos;
    CHECK(projectile_spawn_foe_ball(&rig.game.foe_balls,
                                    (Vec2){ at.x + 20.0f, at.y - 6.0f },
                                    (Vec2){ -120.0f, 0.0f }, (PassBand){ 0 }));
    bool burst = false;
    for (int i = 0; i < 30 && !burst; i++) {
        rig_tick(&rig, 0);
        burst = rig.game.foe_balls.items[0].state != PROJECTILE_FLYING;
    }
    CHECK(burst);
    game_free(&rig.game);
}

static void test_while_he_has_it_shift_throws_no_snow_or_cane(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    int thrown = 0;
    rig_tick(&rig, BUTTON_SNOW);
    for (int i = 0; i < 20; i++) {
        rig_tick(&rig, BUTTON_SNOW);
        for (int b = 0; b < MAX_PROJECTILES; b++) {
            thrown += rig.game.projectiles.items[b].state != PROJECTILE_INACTIVE;
        }
    }
    CHECK(thrown == 0);
    CHECK(!rig.game.player.snow_active);
    game_free(&rig.game);
}

static void fall_out_of_the_world(Rig *rig)
{
    const int deaths = rig->game.deaths;
    rig->game.player.body.pos.y = (float)(SCREEN_H + 200);
    for (int i = 0; i < 400 && rig->game.deaths == deaths; i++) {
        rig_tick(rig, 0);
    }
    CHECK(rig->game.deaths == deaths + 1);
}

static void test_falling_into_a_pit_puts_the_boomerang_back_on_the_nearest_ground_beside_it(void)
{
    Rig rig;
    rig_init(&rig);
    const BoomerangPickup home = rig.game.boomerang_item;
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    rig_tick(&rig, BUTTON_SNOW);
    for (int i = 0; i < 60 && !rig.game.player.boomerang.flying; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.player.boomerang.flying);            /* it is out when he falls */

    fall_out_of_the_world(&rig);
    CHECK(!rig.game.player.has_boomerang);              /* he has lost it... */
    CHECK(!rig.game.player.boomerang.flying);
    CHECK(rig.game.boomerang_item.active);              /* ...it is back in the snow, beside where he fell (he fell at x 40) */
    CHECK(rig.game.boomerang_item.base.x != home.base.x);   /* not where it first appeared */
    CHECK(fabsf(rig.game.boomerang_item.base.x - 40.0f) <= (float)(2 * TILE_SIZE));
    const int at = (int)(rig.game.boomerang_item.base.x / (float)TILE_SIZE);
    CHECK(tilemap_is_solid(&rig.game.map, at, (int)(rig.game.boomerang_item.base.y / (float)TILE_SIZE)));

    /* And he can take it again, as before. */
    rig_ticks(&rig, 0, 600);
    put_bernie(&rig, rig.game.boomerang_item.base.x - 6.0f);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_boomerang && !rig.game.boomerang_item.active);
    game_free(&rig.game);
}

static void test_the_fallen_boomerang_makes_way_for_the_cane_that_took_its_place(void)
{
    /* He swapped a cane for it: the cane stands where it was. After a fall the
     * boomerang goes on the next stone over rather than on top of the cane. */
    Rig rig;
    rig_init(&rig);
    take_the_cane(&rig);
    const BoomerangPickup home = rig.game.boomerang_item;
    put_bernie(&rig, home.base.x - 6.0f);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_boomerang);
    CHECK(canes_count(&rig.game.canes) == 1);

    fall_out_of_the_world(&rig);
    CHECK(rig.game.boomerang_item.active && !rig.game.player.has_boomerang);
    CHECK(canes_count(&rig.game.canes) == 1);           /* the cane stays */
    const float apart = fabsf(rig.game.boomerang_item.base.x - home.base.x);
    CHECK(apart >= (float)TILE_SIZE * 0.75f);
    CHECK(apart <= (float)(4 * TILE_SIZE));
    CHECK_NEAR(rig.game.boomerang_item.base.y, home.base.y, 0.001f);
    game_free(&rig.game);
}

static void test_a_new_level_has_a_new_boomerang(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, VIEW_W, 31, &params));
    CHECK(game.boomerang_item.active);
    CHECK(game.boomerang_item.base.x < (float)(game.map.cols * TILE_SIZE) / 2.0f);
    game_free(&game);
}

static void test_its_spin_is_a_loop_that_lasts_while_it_flies(void)
{
    Rig rig;
    rig_init(&rig);
    take_it(&rig);
    put_bernie(&rig, 40.0f);
    CHECK(rig.sfx.loop.sound == SOUND_BOOMERANG_WHIRR);
    CHECK(rig.sfx.loop.gain == 0.0f);               /* silent in his hand */

    float out_pitch = 0.0f;
    float back_pitch = 0.0f;
    int loud_ticks = 0;
    int flying_ticks = 0;
    rig_tick(&rig, BUTTON_SNOW);
    for (int i = 0; i < 200; i++) {
        rig_tick(&rig, 0);
        const Boomerang *boom = &rig.game.player.boomerang;
        if (!boom->flying) {
            CHECK(rig.sfx.loop.gain == 0.0f);       /* it stops the moment it is caught */
            if (flying_ticks > 0) {
                break;
            }
            continue;
        }
        flying_ticks++;
        loud_ticks += rig.sfx.loop.gain > 0.1f;
        CHECK(rig.sfx.loop.gain <= 1.0f);
        CHECK(fabsf(rig.sfx.loop.pan) <= 1.0f);
        if (boom->u > 0.15f && boom->u < 0.3f) {
            out_pitch = rig.sfx.loop.pitch;
        }
        if (boom->u > 0.7f && boom->u < 0.85f) {
            back_pitch = rig.sfx.loop.pitch;
        }
    }
    CHECK(loud_ticks == flying_ticks && flying_ticks > 60);
    CHECK(out_pitch < 1.0f);                        /* going away: lower... */
    CHECK(back_pitch > 1.0f);                       /* ...coming back: higher */
    game_free(&rig.game);
}

static void test_a_snowman_at_the_edge_of_the_world_leaves_it_only_the_inside(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 40, SCREEN_H / TILE_SIZE));
    SnowmanField snowmen;
    snowmen_clear(&snowmen);
    const int row = 8;
    for (int col = 0; col < 8; col++) {
        tilemap_set(&map, col, row, TILE_BRICK);
    }
    CHECK(snowmen_add(&snowmen, (Vec2){ 1.5f * TILE_SIZE, (float)(row * TILE_SIZE) + 1.0f },
                      false, 0, 0, 50, 50, 50));
    BoomerangPickup item;
    CHECK(boomerang_pickup_place_by_snowman(&item, &map, &snowmen, 3, 0, 10));
    CHECK(item.base.x > 0.0f && (int)(item.base.x / (float)TILE_SIZE) >= 0);   /* never off the map */
    tilemap_free(&map);

    /* Too near the top for the air it needs above its stone: nowhere. */
    CHECK(tilemap_init(&map, 40, SCREEN_H / TILE_SIZE));
    for (int col = 0; col < 8; col++) {
        tilemap_set(&map, col, 2, TILE_BRICK);
    }
    snowmen_clear(&snowmen);
    CHECK(snowmen_add(&snowmen, (Vec2){ 3.5f * TILE_SIZE, (float)(2 * TILE_SIZE) + 1.0f },
                      false, 0, 0, 50, 50, 50));
    CHECK(!boomerang_pickup_place_by_snowman(&item, &map, &snowmen, 3, 0, 10));
    tilemap_free(&map);
}

static void test_thrown_to_the_left_it_spins_the_other_way_and_the_angle_stays_in_a_turn(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 40, SCREEN_H / TILE_SIZE));
    DebrisPool debris;
    debris_pool_clear(&debris);
    PenguinField penguins;
    penguins_clear(&penguins);
    Boomerang left;
    Boomerang right;
    const Vec2 hand = { 300.0f, 100.0f };
    boomerang_launch(&left, hand, -1);
    boomerang_launch(&right, hand, 1);
    for (int i = 0; i < 30; i++) {
        boomerang_update(&left, hand, &map, &debris, &penguins);
        boomerang_update(&right, hand, &map, &debris, &penguins);
        CHECK(left.spin >= 0.0f && left.spin <= 360.0f);       /* 360 is 0: a turn is a turn */
        CHECK(right.spin >= 0.0f && right.spin <= 360.0f);
    }
    CHECK(left.flying && right.flying);
    CHECK_NEAR(fmodf(left.spin + right.spin, 360.0f), 0.0, 0.01);    /* mirror images */
    tilemap_free(&map);
}

void test_boomerang(void)
{
    test_the_curve_is_a_slanted_ellipse();
    test_every_level_has_one_beside_a_snowman();
    test_a_terrace_is_added_when_chance_gave_no_snowman();
    test_without_terraces_it_is_stuck_in_the_snow();
    test_it_is_not_always_in_the_same_place();
    test_placing_it_needs_a_flat_snowy_spot();
    test_placing_it_beside_a_given_snowman();
    test_standing_in_front_of_it();
    test_ducking_in_front_of_it_takes_it();
    test_shift_throws_it_out_and_it_comes_back_to_his_hand();
    test_swapping_a_cane_for_the_boomerang_and_back();
    test_a_cane_keeps_its_wear_through_a_swap();
    test_swapping_one_cane_for_another();
    test_the_boomerang_goes_down_where_a_cane_stood();
    test_nothing_is_swapped_while_the_boomerang_is_out_or_being_thrown();
    test_a_swap_needs_a_place_for_what_is_in_his_hand();
    test_a_cane_grabbed_for_a_throw_keeps_its_wear();
    test_the_boomerang_can_be_thrown_in_mid_air();
    test_the_boomerang_can_be_thrown_while_falling();
    test_landing_in_the_middle_of_an_air_throw_does_not_plant_him();
    test_a_cane_can_be_thrown_in_mid_air();
    test_scooping_snow_and_grabbing_still_need_the_ground();
    test_it_can_be_thrown_again_and_again();
    test_he_can_move_while_it_is_in_the_air_and_it_still_finds_him();
    test_it_comes_back_even_when_he_is_taken_far_away();
    test_a_present_in_its_way_is_broken_and_it_flies_on();
    test_it_knocks_a_penguin_down();
    test_a_wall_turns_it_back_at_once();
    test_a_snowmans_ball_bursts_on_it();
    test_while_he_has_it_shift_throws_no_snow_or_cane();
    test_falling_into_a_pit_puts_the_boomerang_back_on_the_nearest_ground_beside_it();
    test_the_fallen_boomerang_makes_way_for_the_cane_that_took_its_place();
    test_a_new_level_has_a_new_boomerang();
    test_its_spin_is_a_loop_that_lasts_while_it_flies();
    test_a_snowman_at_the_edge_of_the_world_leaves_it_only_the_inside();
    test_thrown_to_the_left_it_spins_the_other_way_and_the_angle_stays_in_a_turn();
}
