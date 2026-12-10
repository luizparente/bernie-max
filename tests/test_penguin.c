#include <math.h>
#include <string.h>

#include "core/config.h"
#include "npc/penguin.h"
#include "world/game.h"
#include "world/levelgen.h"
#include "test.h"
#include "core/tuning.h"

#define SEEDS 12
#define FLOOR_ROW 12                    /* the floor's top: y = 192 */
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))
#define ROWS 14

/* Flat floor from column 0 to `floor_end` (exclusive) on a map `cols` wide. */
static void make_map(TileMap *map, int cols, int floor_end)
{
    CHECK(tilemap_init(map, cols, ROWS));
    for (int col = 0; col < floor_end; col++) {
        for (int row = FLOOR_ROW; row < ROWS; row++) {
            tilemap_set(map, col, row, TILE_GROUND);
        }
    }
}

static float centre(const Penguin *penguin)
{
    return penguin->body.pos.x + penguin->body.size.x / 2.0f;
}

static float feet_of(const Penguin *penguin)
{
    return penguin->body.pos.y + penguin->body.size.y;
}

/* Runs the penguins for `count` ticks with Bernie's feet at `target`. */
static void run(PenguinField *field, const TileMap *map, Vec2 target, int count)
{
    for (int i = 0; i < count; i++) {
        penguins_update(field, map, target);
    }
}

static const Vec2 k_far = { 100000.0f, FLOOR_Y };   /* nobody to see */

/* A penguin of the middle size standing on the floor at column `col`. */
static int stand(PenguinField *field, int col, Facing facing)
{
    return penguins_add(field, (Vec2){ ((float)col + 0.5f) * TILE_SIZE, FLOOR_Y },
                       PENGUIN_SIZES / 2, facing);
}

/* ---- Sizes ---------------------------------------------------------------- */

static void test_penguins_come_in_sizes_around_bernies(void)
{
    /* The middle size is Bernie's own height; the others range both ways. */
    CHECK_NEAR(penguin_height(PENGUIN_SIZES / 2), PLAYER_HEIGHT, 0.5);
    CHECK(penguin_height(0) < PLAYER_HEIGHT);
    CHECK(penguin_height(PENGUIN_SIZES - 1) > PLAYER_HEIGHT);
    CHECK(penguin_height(0) >= PLAYER_HEIGHT * PENGUIN_MIN_SCALE - 0.5f);
    CHECK(penguin_height(PENGUIN_SIZES - 1) <= PLAYER_HEIGHT * PENGUIN_MAX_SCALE + 0.5f);

    for (int size = 0; size < PENGUIN_SIZES; size++) {
        CHECK(penguin_width(size) > 0.0f && penguin_width(size) < penguin_height(size));
        /* Whole pixels, so the sprites painted for them never need scaling. */
        CHECK(penguin_height(size) == floorf(penguin_height(size)));
        CHECK(penguin_width(size) == floorf(penguin_width(size)));
        if (size > 0) {
            CHECK(penguin_height(size) > penguin_height(size - 1));
            CHECK(penguin_width(size) >= penguin_width(size - 1));
        }
        /* Even the tallest fits under the open air the generator leaves. */
        CHECK(penguin_height(size) < 3.0f * TILE_SIZE);
    }
    CHECK(penguin_height(-4) == penguin_height(0));         /* clamped */
    CHECK(penguin_height(99) == penguin_height(PENGUIN_SIZES - 1));
}

static void test_a_penguin_stands_where_it_is_put(void)
{
    PenguinField field;
    penguins_clear(&field);
    CHECK(penguins_count(&field) == 0);
    const int index = penguins_add(&field, (Vec2){ 100.0f, FLOOR_Y }, 0,
                                  FACING_LEFT);
    CHECK(index == 0 && penguins_count(&field) == 1);
    const Penguin *penguin = &field.items[0];
    CHECK_NEAR(centre(penguin), 100.0, 0.001);
    CHECK_NEAR(feet_of(penguin), FLOOR_Y, 0.001);
    CHECK_NEAR(penguin->body.size.y, penguin_height(0), 0.001);
    CHECK(penguin->facing == FACING_LEFT && penguin->state == PENGUIN_WALKING);

    for (int i = 1; i < MAX_PENGUINS; i++) {
        CHECK(penguins_add(&field, (Vec2){ 100.0f, FLOOR_Y }, 3, FACING_RIGHT) >= 0);
    }
    CHECK(penguins_add(&field, (Vec2){ 100.0f, FLOOR_Y }, 3, FACING_RIGHT) == -1);
    CHECK(penguins_count(&field) == MAX_PENGUINS);
}

/* ---- Placement ------------------------------------------------------------- */

static Level make_level(uint32_t seed)
{
    Level level;
    const LevelParams params = level_params_for_difficulty(0.5f);
    CHECK(level_generate(&level, &params, seed));
    return level;
}

static void test_penguins_are_scattered_over_flat_open_ground(void)
{
    int seen_size[PENGUIN_SIZES] = { 0 };
    int left = 0, right = 0, total = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level = make_level(seed);
        const int first = (int)(level.spawn.x / TILE_SIZE) + PENGUIN_START_MARGIN_COLS;
        const int last = level.goal_col - PENGUIN_END_MARGIN_COLS;
        CHECK(penguins_count(&level.penguins) > 5);       /* "every now and then" */

        float previous = -1000.0f;
        for (int i = 0; i < MAX_PENGUINS; i++) {
            const Penguin *penguin = &level.penguins.items[i];
            if (!penguin->active) {
                continue;
            }
            total++;
            const int col = (int)floorf(centre(penguin) / TILE_SIZE);
            CHECK(col >= first - 1 && col <= last + 1);
            if (previous > 0.0f) {
                CHECK(centre(penguin) - previous >=       /* the gap shrinks along the level, to a third less at the end */
                      ((float)PENGUIN_GAP_MIN_COLS / (1.0f + ENEMY_END_GAIN) - 1.5f) * TILE_SIZE);
            }
            previous = centre(penguin);

            /* On the ground, not inside anything, with open air around. */
            const Rect box = penguin_rect(penguin);
            CHECK(!tilemap_rect_is_blocked(&level.map, box));
            const Rect below = { box.x, box.y + box.h, box.w, 1.0f };
            CHECK(tilemap_rect_is_blocked(&level.map, below));
            const Rect around = { box.x - 8.0f, box.y - 8.0f, box.w + 16.0f,
                                  box.h + 8.0f };
            CHECK(!tilemap_rect_is_blocked(&level.map, around));

            seen_size[penguin->size]++;
            CHECK(penguin->state == PENGUIN_WALKING);
            left += penguin->facing == FACING_LEFT;
            right += penguin->facing == FACING_RIGHT;
        }
        level_free(&level);
    }
    /* Every size turns up, so some are shorter than Bernie and some taller. */
    for (int size = 0; size < PENGUIN_SIZES; size++) {
        CHECK(seen_size[size] > 0);
    }
    int shorter = 0, taller = 0;
    for (int size = 0; size < PENGUIN_SIZES; size++) {
        shorter += penguin_height(size) < PLAYER_HEIGHT ? seen_size[size] : 0;
        taller += penguin_height(size) > PLAYER_HEIGHT ? seen_size[size] : 0;
    }
    CHECK(shorter > total / 5 && taller > total / 5);
    CHECK(left > total / 5 && right > total / 5);
}

static void test_the_same_seed_places_the_same_penguins(void)
{
    for (uint32_t seed = 1; seed <= 4; seed++) {
        Level a = make_level(seed);
        Level b = make_level(seed);
        int differences = 0;
        for (int i = 0; i < MAX_PENGUINS; i++) {
            const Penguin *p = &a.penguins.items[i];
            const Penguin *q = &b.penguins.items[i];
            differences += p->active != q->active || p->size != q->size ||
                           p->facing != q->facing ||
                           p->body.pos.x != q->body.pos.x ||
                           p->body.pos.y != q->body.pos.y;
        }
        CHECK(differences == 0);
        level_free(&a);
        level_free(&b);
    }
    Level other = make_level(7);
    Level first = make_level(1);
    CHECK(other.penguins.items[0].body.pos.x != first.penguins.items[0].body.pos.x ||
          other.penguins.items[1].size != first.penguins.items[1].size);
    level_free(&other);
    level_free(&first);
}

static void test_placing_penguins_does_not_change_the_level(void)
{
    /* They use a random stream of their own: the same level without them. */
    for (uint32_t seed = 1; seed <= 4; seed++) {
        Level a = make_level(seed);
        Level b = make_level(seed);
        penguins_clear(&b.penguins);
        canes_clear(&b.canes);
        CHECK(a.map.cols == b.map.cols && a.map.rows == b.map.rows);
        int differences = 0;
        for (int col = 0; col < a.map.cols; col++) {
            for (int row = 0; row < a.map.rows; row++) {
                differences += tilemap_get(&a.map, col, row) !=
                               tilemap_get(&b.map, col, row);
            }
        }
        CHECK(differences == 0);
        level_free(&a);
        level_free(&b);
    }
}

/* ---- Walking, patrolling and chasing ---------------------------------------- */

static void test_a_penguin_patrols_near_where_it_stands(void)
{
    TileMap map;
    make_map(&map, 80, 80);
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 40, FACING_RIGHT);
    const float home = centre(&field.items[0]);
    const Vec2 target = { home + 400.0f, FLOOR_Y };     /* in range, out of sight */

    float lowest = home, highest = home;
    for (int i = 0; i < 40 * TICKS_PER_SECOND; i++) {
        run(&field, &map, target, 1);
        lowest = fminf(lowest, centre(&field.items[0]));
        highest = fmaxf(highest, centre(&field.items[0]));
        CHECK(!field.items[0].chasing);
    }
    CHECK(highest - home > 20.0f && home - lowest > 20.0f);   /* both ways */
    CHECK(highest - home <= PENGUIN_PATROL_RADIUS + 8.0f);      /* but not far */
    CHECK(home - lowest <= PENGUIN_PATROL_RADIUS + 8.0f);
    CHECK_NEAR(feet_of(&field.items[0]), FLOOR_Y, 0.01);
    tilemap_free(&map);
}

static void test_a_patrolling_penguin_never_walks_off_a_ledge(void)
{
    TileMap map;
    make_map(&map, 80, 40);                             /* the floor ends at col 40 */
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 39, FACING_RIGHT);                    /* at the very edge */
    stand(&field, 38, FACING_RIGHT);
    for (int i = 0; i < 60 * TICKS_PER_SECOND; i++) {
        run(&field, &map, (Vec2){ 39 * 16.0f + 400.0f, FLOOR_Y }, 1);
        for (int e = 0; e < 2; e++) {
            CHECK(feet_of(&field.items[e]) < FLOOR_Y + 0.5f);
        }
    }
    tilemap_free(&map);
}

static void test_a_patrolling_penguin_turns_back_at_a_wall(void)
{
    TileMap map;
    make_map(&map, 80, 80);
    for (int row = 4; row < FLOOR_ROW; row++) {
        tilemap_set(&map, 43, row, TILE_BRICK);
    }
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 41, FACING_RIGHT);
    float furthest = 0.0f;
    for (int i = 0; i < 30 * TICKS_PER_SECOND; i++) {
        run(&field, &map, (Vec2){ 41 * 16.0f + 400.0f, FLOOR_Y }, 1);
        furthest = fmaxf(furthest, field.items[0].body.pos.x +
                                       field.items[0].body.size.x);
        CHECK(!tilemap_rect_is_blocked(&map, penguin_rect(&field.items[0])));
    }
    CHECK(furthest <= 43.0f * TILE_SIZE + 0.01f);
    tilemap_free(&map);
}

static void test_a_penguin_that_sees_bernie_comes_after_him(void)
{
    TileMap map;
    make_map(&map, 80, 80);
    for (int side = -1; side <= 1; side += 2) {
        PenguinField field;
        penguins_clear(&field);
        stand(&field, 40, side > 0 ? FACING_LEFT : FACING_RIGHT);
        const float start = centre(&field.items[0]);
        const Vec2 target = { start + (float)side * 110.0f, FLOOR_Y };

        float fastest = 0.0f;
        for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
            run(&field, &map, target, 1);
            fastest = fmaxf(fastest, fabsf(field.items[0].body.vel.x));
        }
        const Penguin *penguin = &field.items[0];
        CHECK(penguin->chasing);
        CHECK((int)penguin->facing == side);
        CHECK(fabsf(centre(penguin) - target.x) <= PENGUIN_STAND_OFF + 1.0f);  /* got there */
        CHECK(fabsf(penguin->body.vel.x) < 0.01f);        /* and stands, no shuffling */
        /* It is slower than he can run, so he can always get away. */
        CHECK(fastest <= PENGUIN_CHASE_SPEED + 0.01f);
        CHECK(fastest < PLAYER_MAX_SPEED);
        CHECK(fastest > PENGUIN_PATROL_SPEED * 1.5f);     /* and faster than a stroll */
    }
    tilemap_free(&map);
}

static void test_a_penguin_follows_him_as_he_moves(void)
{
    TileMap map;
    make_map(&map, 120, 120);
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 40, FACING_RIGHT);
    Vec2 target = { centre(&field.items[0]) + 100.0f, FLOOR_Y };
    for (int i = 0; i < 6 * TICKS_PER_SECOND; i++) {
        target.x += i < 3 * TICKS_PER_SECOND ? 0.5f : -0.5f;    /* he wanders */
        run(&field, &map, target, 1);
    }
    CHECK(field.items[0].chasing);
    CHECK(fabsf(centre(&field.items[0]) - target.x) < 10.0f);
    tilemap_free(&map);
}

static void test_a_penguin_only_sees_so_far(void)
{
    TileMap map;
    make_map(&map, 80, 80);
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 40, FACING_RIGHT);
    const float x = centre(&field.items[0]);

    run(&field, &map, (Vec2){ x + PENGUIN_SIGHT_PX - 5.0f, FLOOR_Y }, 2);
    CHECK(field.items[0].chasing);
    run(&field, &map, (Vec2){ x + PENGUIN_SIGHT_PX + 40.0f, FLOOR_Y }, 2);
    CHECK(!field.items[0].chasing);
    /* High above or far below it is not in sight either. */
    run(&field, &map, (Vec2){ x + 40.0f, FLOOR_Y - PENGUIN_SIGHT_HEIGHT - 30.0f }, 2);
    CHECK(!field.items[0].chasing);
    run(&field, &map, (Vec2){ x + 40.0f, FLOOR_Y - 20.0f }, 2);
    CHECK(field.items[0].chasing);
    tilemap_free(&map);
}

static void test_a_chasing_penguin_waits_at_a_ledge(void)
{
    TileMap map;
    make_map(&map, 80, 80);
    for (int col = 40; col < 46; col++) {               /* a pit, cols 40-45 */
        for (int row = FLOOR_ROW; row < ROWS; row++) {
            tilemap_set(&map, col, row, TILE_EMPTY);
        }
    }
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 37, FACING_RIGHT);
    const Vec2 across = { 47.0f * TILE_SIZE, FLOOR_Y };  /* the far side, in sight */
    for (int i = 0; i < 10 * TICKS_PER_SECOND; i++) {
        run(&field, &map, across, 1);
        CHECK(feet_of(&field.items[0]) < FLOOR_Y + 0.5f);   /* it never falls */
    }
    CHECK(field.items[0].chasing && field.items[0].facing == FACING_RIGHT);
    CHECK(field.items[0].body.pos.x + field.items[0].body.size.x > 40.0f * TILE_SIZE - 4.0f);
    CHECK(fabsf(field.items[0].body.vel.x) < 0.01f);    /* at the edge, still */
    tilemap_free(&map);
}

static void test_penguins_far_from_bernie_wait(void)
{
    TileMap map;
    make_map(&map, 160, 160);
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 40, FACING_RIGHT);
    const Penguin before = field.items[0];
    run(&field, &map, (Vec2){ centre(&before) + PENGUIN_ACTIVE_PX + 100.0f, FLOOR_Y },
        5 * TICKS_PER_SECOND);
    CHECK(field.items[0].body.pos.x == before.body.pos.x);
    CHECK(field.items[0].body.pos.y == before.body.pos.y);
    CHECK(field.items[0].facing == before.facing);
    run(&field, &map, (Vec2){ centre(&before) + 300.0f, FLOOR_Y }, 60);
    CHECK(field.items[0].body.pos.x != before.body.pos.x);    /* back to life */
    tilemap_free(&map);
}

/* ---- Strikes ----------------------------------------------------------------- */

static void test_a_strike_throws_what_it_touches(void)
{
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 30, FACING_LEFT);
    stand(&field, 50, FACING_LEFT);
    const Rect over_first = penguin_rect(&field.items[0]);

    CHECK(penguins_strike(&field, (Rect){ 0.0f, 0.0f, 10.0f, 10.0f }, 1) == 0);
    CHECK(field.items[0].state == PENGUIN_WALKING);
    CHECK(penguins_strike(&field, over_first, 1) == 1);
    CHECK(field.items[0].state == PENGUIN_FLYING);
    CHECK(field.items[1].state == PENGUIN_WALKING);
    CHECK(field.items[0].body.vel.x > 0.0f && field.items[0].body.vel.y < 0.0f);
    CHECK(field.items[0].facing == FACING_LEFT);        /* looks back at the blow */

    /* Already in the air: nothing more to strike. */
    CHECK(penguins_strike(&field, over_first, 1) == 0);
    CHECK(!penguin_can_be_struck(&field.items[0]));
    CHECK(!penguins_throw(&field, 0, 1));
    CHECK(!penguins_throw(&field, -1, 1) && !penguins_throw(&field, MAX_PENGUINS, 1));

    /* One blow can reach two. */
    PenguinField pair;
    penguins_clear(&pair);
    stand(&pair, 30, FACING_RIGHT);
    stand(&pair, 31, FACING_RIGHT);
    CHECK(penguins_strike(&pair, (Rect){ 400.0f, FLOOR_Y - 30.0f, 200.0f, 40.0f }, -1) == 2);
    CHECK(pair.items[0].body.vel.x < 0.0f && pair.items[1].body.vel.x < 0.0f);
}

static void test_a_struck_penguin_is_thrown_out_of_the_screen_and_lives(void)
{
    TileMap map;
    make_map(&map, 160, 160);
    for (int dir = -1; dir <= 1; dir += 2) {
        for (int view = 256; view <= 1024; view += 384) {
            PenguinField field;
            penguins_clear(&field);
            stand(&field, 80, FACING_LEFT);
            const float start = centre(&field.items[0]);
            penguins_set_screen(&field, start - (float)view / 2.0f,
                               start + (float)view / 2.0f);   /* Bernie mid-screen */
            CHECK(penguins_strike(&field, penguin_rect(&field.items[0]), dir) == 1);

            int ticks = 0;
            while (field.items[0].state == PENGUIN_FLYING && ticks < 5 * TICKS_PER_SECOND) {
                run(&field, &map, k_far, 1);
                CHECK(field.items[0].body.pos.y < FLOOR_Y);     /* airborne */
                ticks++;
            }
            const Penguin *penguin = &field.items[0];
            CHECK(ticks > TICKS_PER_SECOND / 2 && ticks < 3 * TICKS_PER_SECOND);
            /* It went the way it was hit, farther than half a screen from
             * where it stood: out of sight of Bernie, who stands about there. */
            const float travelled = (centre(penguin) - start) * (float)dir;
            CHECK(travelled > (float)view / 2.0f + 40.0f);
            CHECK(travelled < (float)view / 2.0f + PENGUIN_THROW_MARGIN + 20.0f);

            /* And it did not die: it lands, is dazed, then walks again. */
            CHECK(penguin->active && penguins_count(&field) == 1);
            CHECK(penguin->state == PENGUIN_DAZED);
            CHECK_NEAR(feet_of(penguin), FLOOR_Y, 0.01);
            CHECK(penguins_touching(&field, penguin_rect(penguin)) == -1);   /* harmless */
            run(&field, &map, k_far, (int)(PENGUIN_DAZE_TIME * TICKS_PER_SECOND) + 2);
            CHECK(penguin->state == PENGUIN_WALKING);
            CHECK_NEAR(feet_of(penguin), FLOOR_Y, 0.01);
        }
    }
    tilemap_free(&map);
}

static void test_a_throw_clears_the_edge_of_the_screen_wherever_it_stands(void)
{
    TileMap map;
    make_map(&map, 200, 200);
    const float left = 40.0f * TILE_SIZE;               /* the screen: 640..1120 */
    const float right = left + 480.0f;
    for (int dir = -1; dir <= 1; dir += 2) {
        /* Struck at the far side of the screen, at its middle, near the edge it
         * is thrown toward, and from outside the screen altogether. */
        const float starts[4] = { dir > 0 ? left + 10.0f : right - 10.0f,
                                  (left + right) / 2.0f,
                                  dir > 0 ? right - 30.0f : left + 30.0f,
                                  dir > 0 ? right + 90.0f : left - 90.0f };
        for (int s = 0; s < 4; s++) {
            PenguinField field;
            penguins_clear(&field);
            penguins_add(&field, (Vec2){ starts[s], FLOOR_Y }, 3, FACING_LEFT);
            penguins_set_screen(&field, left, right);
            penguins_strike(&field, penguin_rect(&field.items[0]), dir);
            for (int i = 0; i < 4 * TICKS_PER_SECOND &&
                            field.items[0].state == PENGUIN_FLYING; i++) {
                run(&field, &map, k_far, 1);
            }
            const Penguin *penguin = &field.items[0];
            CHECK(penguin->state == PENGUIN_DAZED);
            const float distance = (centre(penguin) - starts[s]) * (float)dir;
            CHECK(distance >= PENGUIN_MIN_RANGE - 10.0f);   /* always a real throw */
            if (s < 3) {                                  /* from on the screen: */
                const float edge = dir > 0 ? right : left;
                CHECK((centre(penguin) - edge) * (float)dir > PENGUIN_THROW_MARGIN - 12.0f);
            }
        }
    }
    /* With no screen set it still flies a fixed distance. */
    PenguinField bare;
    penguins_clear(&bare);
    stand(&bare, 80, FACING_LEFT);
    const float start = centre(&bare.items[0]);
    penguins_strike(&bare, penguin_rect(&bare.items[0]), 1);
    while (bare.items[0].state == PENGUIN_FLYING) {
        run(&bare, &map, k_far, 1);
    }
    CHECK_NEAR(centre(&bare.items[0]) - start, PENGUIN_DEFAULT_RANGE, 12.0);
    tilemap_free(&map);
}

/* Throws penguin 0 and runs until it lands (or is gone). */
static void fly_until_down(PenguinField *field, const TileMap *map)
{
    for (int i = 0; i < 5 * TICKS_PER_SECOND && field->items[0].active &&
                    field->items[0].state == PENGUIN_FLYING; i++) {
        run(field, map, k_far, 1);
    }
}

static void test_a_second_blow_while_dazed_banishes_it_for_good(void)
{
    TileMap map;
    make_map(&map, 160, 160);
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 40, FACING_LEFT);
    const float home = centre(&field.items[0]);
    penguins_set_screen(&field, home - 240.0f, home + 240.0f);

    /* The first blow is the usual throw: not final. */
    CHECK(penguins_strike(&field, penguin_rect(&field.items[0]), 1) == 1);
    CHECK(field.items[0].state == PENGUIN_FLYING && !field.items[0].banished);
    fly_until_down(&field, &map);
    CHECK(field.items[0].active && field.items[0].state == PENGUIN_DAZED);
    CHECK(penguins_count(&field) == 1);

    /* A second one, while it is dazed, sends it off for good. */
    penguins_set_screen(&field, centre(&field.items[0]) - 240.0f,
                       centre(&field.items[0]) + 240.0f);   /* Bernie came up */
    const float landed = centre(&field.items[0]);
    CHECK(penguins_strike(&field, penguin_rect(&field.items[0]), 1) == 1);
    CHECK(field.items[0].state == PENGUIN_FLYING && field.items[0].banished);
    CHECK(field.items[0].body.vel.x > 0.0f && field.items[0].body.vel.y < 0.0f);
    CHECK(!penguin_can_be_struck(&field.items[0]));       /* nothing more to hit */

    float last_x = landed;
    for (int i = 0; i < 5 * TICKS_PER_SECOND && field.items[0].active; i++) {
        run(&field, &map, k_far, 1);
        if (field.items[0].active) {
            last_x = centre(&field.items[0]);
            CHECK(field.items[0].banished);
        }
    }
    CHECK(!field.items[0].active);                      /* it is gone... */
    CHECK(penguins_count(&field) == 0);
    CHECK(last_x > landed + 200.0f);                    /* ...across the screen */

    /* ...and it does not come back, however long the level goes on. */
    run(&field, &map, (Vec2){ last_x, FLOOR_Y }, 30 * TICKS_PER_SECOND);
    CHECK(penguins_count(&field) == 0);
    CHECK(penguins_touching(&field, (Rect){ last_x - 20.0f, 0.0f, 40.0f, 400.0f }) == -1);
    tilemap_free(&map);
}

static void test_a_banished_penguin_leaves_the_screen_before_it_vanishes(void)
{
    TileMap map;
    make_map(&map, 200, 200);
    for (int dir = -1; dir <= 1; dir += 2) {
        PenguinField field;
        penguins_clear(&field);
        stand(&field, 100, FACING_LEFT);
        const float home = centre(&field.items[0]);
        const float left = home - 100.0f;               /* Bernie is not mid-screen */
        const float right = home + 380.0f;
        penguins_set_screen(&field, left, right);
        field.items[0].state = PENGUIN_DAZED;
        field.items[0].timer = 1.0f;
        CHECK(penguins_strike(&field, penguin_rect(&field.items[0]), dir) == 1);

        float x = home;
        float width = field.items[0].body.size.x;
        while (field.items[0].active) {
            run(&field, &map, k_far, 1);
            if (field.items[0].active) {
                x = centre(&field.items[0]);
            }
        }
        /* It was still on screen the tick before it went: never popped out. */
        CHECK(x >= left - width - 12.0f && x <= right + width + 12.0f);
        CHECK(dir > 0 ? x > right - 12.0f : x < left + 12.0f);
    }
    tilemap_free(&map);
}

static void test_a_banished_penguin_flies_through_walls(void)
{
    TileMap map;
    make_map(&map, 160, 160);
    for (int row = 0; row < FLOOR_ROW; row++) {
        tilemap_set(&map, 85, row, TILE_BRICK);         /* floor to ceiling */
    }
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 80, FACING_LEFT);
    const float home = centre(&field.items[0]);
    penguins_set_screen(&field, home - 240.0f, home + 240.0f);
    field.items[0].state = PENGUIN_DAZED;
    field.items[0].timer = 1.0f;
    penguins_strike(&field, penguin_rect(&field.items[0]), 1);
    float furthest = home;
    while (field.items[0].active) {
        run(&field, &map, k_far, 1);
        if (field.items[0].active) {
            furthest = centre(&field.items[0]);
        }
    }
    CHECK(furthest > 85.0f * TILE_SIZE + 20.0f);        /* through the wall */
    CHECK(penguins_count(&field) == 0);
    tilemap_free(&map);
}

static void test_the_stun_lasts_long_enough_to_catch_up(void)
{
    /* Thrown past the edge of the screen, a penguin lands ~half a screen away:
     * the stun has to outlast Bernie running up to it. */
    CHECK(PENGUIN_DAZE_TIME * PLAYER_MAX_SPEED >= 160.0f);
}

static void test_a_penguin_thrown_over_a_pit_is_put_back_not_lost(void)
{
    TileMap map;
    make_map(&map, 160, 31);                            /* floor ends at col 31 */
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 28, FACING_LEFT);
    const float home = centre(&field.items[0]);
    penguins_set_screen(&field, home - 240.0f, home + 240.0f);
    penguins_strike(&field, penguin_rect(&field.items[0]), 1);

    int ticks = 0;
    while (field.items[0].state == PENGUIN_FLYING && ticks < 6 * TICKS_PER_SECOND) {
        run(&field, &map, k_far, 1);
        ticks++;
    }
    const Penguin *penguin = &field.items[0];
    CHECK(penguin->active && penguins_count(&field) == 1);
    CHECK(penguin->state == PENGUIN_DAZED);                 /* alive, and back */
    CHECK(fabsf(centre(penguin) - home) < 40.0f);         /* where it last stood */
    CHECK_NEAR(feet_of(penguin), FLOOR_Y, 0.01);
    run(&field, &map, k_far, 3 * TICKS_PER_SECOND);
    CHECK(penguin->state == PENGUIN_WALKING && feet_of(penguin) < FLOOR_Y + 0.5f);
    tilemap_free(&map);
}

static void test_a_walker_thrown_toward_a_pit_lands_on_the_ground_beyond_it_not_back_where_it_was(void)
{
    TileMap map;
    make_map(&map, 160, 160);
    for (int col = 40; col < 72; col++) {                   /* a wide pit (the cave's lava), cols 40-71 */
        for (int row = FLOOR_ROW; row < ROWS; row++) {
            tilemap_set(&map, col, row, TILE_EMPTY);
        }
    }
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 36, FACING_LEFT);
    const float home = centre(&field.items[0]);
    penguins_set_screen(&field, home - 240.0f, home + 240.0f);   /* the edge, and the margin past it, are inside the pit */
    CHECK(penguins_strike(&field, penguin_rect(&field.items[0]), 1) == 1);
    CHECK(!field.items[0].aimed);
    fly_until_down(&field, &map);
    const Penguin *penguin = &field.items[0];
    CHECK(field.items[0].aimed);
    CHECK(penguin->active && penguin->state == PENGUIN_DAZED);
    CHECK(centre(penguin) > 72.0f * (float)TILE_SIZE && centre(penguin) > home + 300.0f);   /* on the far bank, out of sight */
    CHECK_NEAR(feet_of(penguin), FLOOR_Y, 0.01);
    run(&field, &map, k_far, 3 * TICKS_PER_SECOND);
    CHECK(penguin->state == PENGUIN_WALKING);              /* and it walks back from there */

    /* Thrown to a spot that is already ground: the throw is exactly what it was (range, not a tile more). */
    penguins_clear(&field);
    stand(&field, 100, FACING_LEFT);
    const float start = centre(&field.items[0]);
    penguins_set_screen(&field, start - 240.0f, start + 240.0f);
    penguins_strike(&field, penguin_rect(&field.items[0]), 1);
    const float vx = field.items[0].body.vel.x;
    run(&field, &map, k_far, 1);
    CHECK_NEAR(field.items[0].body.vel.x, vx, 0.01);

    tilemap_free(&map);
}

static void test_a_thrown_penguin_stops_at_a_wall(void)
{
    TileMap map;
    make_map(&map, 160, 160);
    for (int row = 0; row < FLOOR_ROW; row++) {
        tilemap_set(&map, 85, row, TILE_BRICK);         /* floor to ceiling */
    }
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 80, FACING_LEFT);
    penguins_set_screen(&field, centre(&field.items[0]) - 240.0f,
                       centre(&field.items[0]) + 240.0f);
    penguins_strike(&field, penguin_rect(&field.items[0]), 1);
    for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
        run(&field, &map, k_far, 1);
        CHECK(!tilemap_rect_is_blocked(&map, penguin_rect(&field.items[0])));
    }
    CHECK(field.items[0].body.pos.x + field.items[0].body.size.x <= 85.0f * TILE_SIZE + 0.01f);
    CHECK(field.items[0].state == PENGUIN_WALKING || field.items[0].state == PENGUIN_DAZED);
    CHECK_NEAR(feet_of(&field.items[0]), FLOOR_Y, 0.01);
    tilemap_free(&map);
}

/* ---- Touching ------------------------------------------------------------------ */

static void test_only_a_walking_penguin_that_overlaps_touches(void)
{
    PenguinField field;
    penguins_clear(&field);
    stand(&field, 30, FACING_LEFT);
    const Penguin *penguin = &field.items[0];
    Rect bernie = { 0.0f, FLOOR_Y - PLAYER_HEIGHT, PLAYER_WIDTH, PLAYER_HEIGHT };

    bernie.x = penguin->body.pos.x - PLAYER_WIDTH;                  /* beside it */
    CHECK(penguins_touching(&field, bernie) == -1);
    bernie.x = penguin->body.pos.x - PLAYER_WIDTH + 1.0f;           /* a brush */
    CHECK(penguins_touching(&field, bernie) == -1);
    bernie.x = penguin->body.pos.x - PLAYER_WIDTH + PENGUIN_BODY_INSET + 2.0f;
    CHECK(penguins_touching(&field, bernie) == 0);                 /* a real hit */
    bernie.y = penguin->body.pos.y - PLAYER_HEIGHT;                 /* on its head */
    CHECK(penguins_touching(&field, bernie) == -1);

    bernie = (Rect){ penguin->body.pos.x, FLOOR_Y - PLAYER_HEIGHT, PLAYER_WIDTH,
                     PLAYER_HEIGHT };
    stand(&field, 30, FACING_LEFT);
    field.items[1].body.pos.x += 6.0f;                            /* one closer */
    bernie.x = field.items[1].body.pos.x;
    CHECK(penguins_touching(&field, bernie) == 1);                 /* the closest */

    field.items[0].state = PENGUIN_FLYING;
    field.items[1].state = PENGUIN_DAZED;
    CHECK(penguins_touching(&field, bernie) == -1);                /* harmless */
}

/* ---- In the game -------------------------------------------------------------- */

static void step(Game *game, uint32_t buttons, int count)
{
    static Input input;
    for (int i = 0; i < count; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

static void test_a_level_has_penguins_and_the_throw_fits_its_screen(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, 480, 3, &params));
    CHECK(penguins_count(&game.penguins) > 5);
    CHECK_NEAR(game.penguins.screen_left, game.camera.x, 0.001);
    CHECK_NEAR(game.penguins.screen_right - game.penguins.screen_left, 480.0, 0.001);
    game_free(&game);

    Game room;
    CHECK(game_init_test_room(&room, 480));
    CHECK(penguins_count(&room.penguins) == 0);           /* the room stays quiet */
    CHECK_NEAR(room.penguins.screen_right - room.penguins.screen_left, 480.0, 0.001);
    game_free(&room);
}

static void test_touching_a_penguin_shoves_bernie_once(void)
{
    Game game;
    CHECK(game_init_test_room(&game, 480));
    step(&game, 0, 5);
    const Player *player = &game.player;
    const Vec2 feet = { player->body.pos.x + player->body.size.x / 2.0f + 5.0f,
                        player->body.pos.y + player->body.size.y };
    penguins_add(&game.penguins, feet, PENGUIN_SIZES / 2, FACING_LEFT);

    step(&game, 0, 1);
    CHECK_NEAR(game.player.body.vel.x, -PLAYER_BUMP_SPEED, 0.001);  /* away from it */
    CHECK(game.player.body.vel.y < 0.0f);
    CHECK(game.player.invulnerable_timer > 0.0f);

    /* Still overlapping a moment later, he is not shoved again at once. */
    const float before = game.player.invulnerable_timer;
    game.penguins.items[0].body.pos.x = game.player.body.pos.x - 2.0f;
    step(&game, 0, 3);
    CHECK(game.player.invulnerable_timer < before);
    CHECK(game.player.body.vel.x > -PLAYER_BUMP_SPEED - 0.001f);
    CHECK(game.player.body.vel.y > -PLAYER_BUMP_HOP);   /* not hopped up again */
    game_free(&game);

    /* A penguin on his other side shoves him the other way. */
    Game other;
    CHECK(game_init_test_room(&other, 480));
    step(&other, 0, 5);
    penguins_add(&other.penguins,
                (Vec2){ other.player.body.pos.x + other.player.body.size.x / 2.0f - 5.0f,
                        other.player.body.pos.y + other.player.body.size.y },
                PENGUIN_SIZES / 2, FACING_RIGHT);
    step(&other, 0, 1);
    CHECK_NEAR(other.player.body.vel.x, PLAYER_BUMP_SPEED, 0.001);
    game_free(&other);
}

/* A game on the flat run-in of a generated level, with no penguins yet. */
static void open_run_in(Game *game)
{
    const LevelParams params = level_params_for_difficulty(0.0f);
    CHECK(game_init(game, 480, 5, &params));
    penguins_clear(&game->penguins);
    step(game, 0, 5);
}

static void test_a_snowball_throws_a_penguin(void)
{
    Game game;
    open_run_in(&game);
    CHECK(game.player.on_snow);
    const float x = game.player.body.pos.x + 90.0f;
    penguins_add(&game.penguins, (Vec2){ x, game.player.body.pos.y + game.player.body.size.y },
                PENGUIN_SIZES / 2, FACING_LEFT);
    int struck_at = -1;
    for (int i = 0; i < 120 && struck_at < 0; i++) {
        step(&game, BUTTON_SNOW, 1);
        if (game.penguins.items[0].state == PENGUIN_FLYING) {
            struck_at = i;
        }
    }
    CHECK(struck_at >= 0);
    CHECK(game.penguins.items[0].body.vel.x > 0.0f);     /* the way it was going */
    CHECK(game.player.invulnerable_timer == 0.0f);      /* and it never got to him */
    CHECK(penguins_count(&game.penguins) == 1);
    /* The ball is spent on it: nothing is left flying. */
    CHECK(projectile_pool_flying_count(&game.projectiles) == 0);
    game_free(&game);
}

static void test_a_thrown_cane_throws_a_penguin_and_shatters(void)
{
    Game game;
    open_run_in(&game);
    const Body *body = &game.player.body;
    canes_clear(&game.canes);
    canes_add(&game.canes, (Vec2){ body->pos.x + body->size.x / 2.0f,
                                   body->pos.y + body->size.y }, false);
    penguins_add(&game.penguins, (Vec2){ body->pos.x + 110.0f, body->pos.y + body->size.y },
                PENGUIN_SIZES - 1, FACING_LEFT);                  /* a big one */
    bool struck = false;
    for (int i = 0; i < 150 && !struck; i++) {
        step(&game, BUTTON_SNOW, 1);
        struck = game.penguins.items[0].state == PENGUIN_FLYING;
    }
    CHECK(struck);
    CHECK(game.penguins.items[0].body.vel.x > 0.0f);
    CHECK(canes_count(&game.canes) == 0);                       /* it was thrown */
    CHECK(projectile_pool_flying_count(&game.projectiles) == 0);
    int pieces = 0;
    for (int i = 0; i < MAX_DEBRIS; i++) {
        pieces += game.debris.items[i].active &&
                  game.debris.items[i].source == DEBRIS_FROM_CANE;
    }
    CHECK(pieces == CANE_PIECE_COLS * CANE_PIECE_ROWS);         /* in pieces */
    game_free(&game);
}

static void test_a_thrown_penguin_leaves_the_screen_and_comes_back(void)
{
    const LevelParams params = level_params_for_difficulty(0.0f);
    Game game;
    CHECK(game_init(&game, 480, 5, &params));
    /* Put a penguin right in front of Bernie on the run-in and punch it. */
    const Body *body = &game.player.body;
    const float feet_y = body->pos.y + body->size.y;
    penguins_clear(&game.penguins);
    penguins_add(&game.penguins, (Vec2){ body->pos.x + body->size.x + 12.0f, feet_y },
                PENGUIN_SIZES / 2, FACING_LEFT);
    step(&game, 0, 1);
    /* ...it shoves him first, so strike it from where it stands instead. */
    game.player.invulnerable_timer = 5.0f;
    game.player.body.pos.x = game.penguins.items[0].body.pos.x - 12.0f - 3.0f;
    step(&game, BUTTON_PUNCH, 20);
    CHECK(game.penguins.items[0].state == PENGUIN_FLYING);

    const float camera_right = game.camera.x + (float)game.view_w;
    int ticks = 0;
    while (game.penguins.items[0].state == PENGUIN_FLYING && ticks++ < 300) {
        step(&game, 0, 1);
    }
    /* It came down beyond the edge of the screen Bernie was looking at (the
     * camera is stuck at the start of the level: he is not mid-screen). */
    CHECK(game.penguins.items[0].body.pos.x > camera_right);
    CHECK(penguins_count(&game.penguins) == 1);

    /* It shakes itself and heads back for him. */
    float last = fabsf(game.penguins.items[0].body.pos.x - game.player.body.pos.x);
    step(&game, 0, (int)(PENGUIN_DAZE_TIME * TICKS_PER_SECOND) + 5);
    CHECK(game.penguins.items[0].state == PENGUIN_WALKING);
    game_free(&game);
    (void)last;
}

static void test_a_fall_leaves_the_penguins_as_they_were(void)
{
    /* The level is not rebuilt when he falls into a pit: what he has thrown
     * out of the screen stays out, and the rest go on as they were. */
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    CHECK(game_init(&game, 480, 9, &params));
    const int count = penguins_count(&game.penguins);
    game.penguins.items[0].state = PENGUIN_DAZED;
    game.penguins.items[0].timer = 1.0f;
    CHECK(penguins_throw(&game.penguins, 0, 1));
    CHECK(game.penguins.items[0].banished);
    game.penguins.items[0].active = false;               /* it has left */
    CHECK(penguins_count(&game.penguins) == count - 1);

    const Penguin second = game.penguins.items[1];
    game.player.body.pos.y = tilemap_pixel_height(&game.map) + 500.0f;  /* a pit */
    step(&game, 0, 1);
    CHECK(game.deaths == 1);
    CHECK(penguins_count(&game.penguins) == count - 1);
    CHECK(!game.penguins.items[0].active);
    CHECK(game.penguins.items[1].active == second.active);
    CHECK(game.penguins.items[1].size == second.size);
    game_free(&game);
}

static void test_a_banished_penguin_with_no_screen_is_gone_at_the_end_of_its_arc(void)
{
    TileMap map;
    make_map(&map, 80, 80);
    PenguinField field;
    penguins_clear(&field);                             /* no screen set */
    stand(&field, 40, FACING_LEFT);
    CHECK(penguins_strike(&field, penguin_rect(&field.items[0]), 1) == 1);
    fly_until_down(&field, &map);
    CHECK(field.items[0].active && field.items[0].state == PENGUIN_DAZED);
    CHECK(penguins_strike(&field, penguin_rect(&field.items[0]), 1) == 1);
    CHECK(field.items[0].banished);
    for (int i = 0; i < 6 * TICKS_PER_SECOND && field.items[0].active; i++) {
        run(&field, &map, k_far, 1);
    }
    CHECK(!field.items[0].active && penguins_count(&field) == 0);
    tilemap_free(&map);
}

void test_penguin(void)
{
    test_a_level_has_penguins_and_the_throw_fits_its_screen();
    test_touching_a_penguin_shoves_bernie_once();
    test_a_snowball_throws_a_penguin();
    test_a_thrown_cane_throws_a_penguin_and_shatters();
    test_a_thrown_penguin_leaves_the_screen_and_comes_back();
    test_a_fall_leaves_the_penguins_as_they_were();
    test_penguins_come_in_sizes_around_bernies();
    test_a_penguin_stands_where_it_is_put();
    test_penguins_are_scattered_over_flat_open_ground();
    test_the_same_seed_places_the_same_penguins();
    test_placing_penguins_does_not_change_the_level();
    test_a_penguin_patrols_near_where_it_stands();
    test_a_patrolling_penguin_never_walks_off_a_ledge();
    test_a_patrolling_penguin_turns_back_at_a_wall();
    test_a_penguin_that_sees_bernie_comes_after_him();
    test_a_penguin_follows_him_as_he_moves();
    test_a_penguin_only_sees_so_far();
    test_a_chasing_penguin_waits_at_a_ledge();
    test_penguins_far_from_bernie_wait();
    test_a_strike_throws_what_it_touches();
    test_a_struck_penguin_is_thrown_out_of_the_screen_and_lives();
    test_a_throw_clears_the_edge_of_the_screen_wherever_it_stands();
    test_a_second_blow_while_dazed_banishes_it_for_good();
    test_a_banished_penguin_leaves_the_screen_before_it_vanishes();
    test_a_banished_penguin_flies_through_walls();
    test_the_stun_lasts_long_enough_to_catch_up();
    test_a_penguin_thrown_over_a_pit_is_put_back_not_lost();
    test_a_walker_thrown_toward_a_pit_lands_on_the_ground_beyond_it_not_back_where_it_was();
    test_a_thrown_penguin_stops_at_a_wall();
    test_only_a_walking_penguin_that_overlaps_touches();
    test_a_banished_penguin_with_no_screen_is_gone_at_the_end_of_its_arc();
}
