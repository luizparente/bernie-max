#include "core/config.h"
#include "world/debris.h"
#include "test.h"
#include "core/tuning.h"

static void test_burst_creates_every_piece(void)
{
    DebrisPool pool;
    debris_pool_clear(&pool);
    CHECK(debris_pool_active_count(&pool) == 0);

    CHECK(debris_burst_tile(&pool, 3, 2, TILE_PRESENT) ==
          DEBRIS_GRID * DEBRIS_GRID);
    CHECK(debris_pool_active_count(&pool) == DEBRIS_GRID * DEBRIS_GRID);

    /* Pieces start inside the tile they came from, one per grid cell. */
    int seen[DEBRIS_GRID][DEBRIS_GRID] = { { 0 } };
    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *d = &pool.items[i];
        if (!d->active) {
            continue;
        }
        CHECK(d->pos.x > 3.0f * TILE_SIZE && d->pos.x < 4.0f * TILE_SIZE);
        CHECK(d->pos.y > 2.0f * TILE_SIZE && d->pos.y < 3.0f * TILE_SIZE);
        seen[d->piece_row][d->piece_col]++;
    }
    for (int r = 0; r < DEBRIS_GRID; r++) {
        for (int c = 0; c < DEBRIS_GRID; c++) {
            CHECK(seen[r][c] == 1);
        }
    }
}

static void test_pieces_fly_up_spread_out_and_fall(void)
{
    DebrisPool pool;
    debris_pool_clear(&pool);
    debris_burst_tile(&pool, 5, 5, TILE_PRESENT);

    float min_vx = 0.0f;
    float max_vx = 0.0f;
    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *d = &pool.items[i];
        if (d->active) {
            CHECK(d->vel.y < 0.0f);         /* everything pops upward */
            min_vx = d->vel.x < min_vx ? d->vel.x : min_vx;
            max_vx = d->vel.x > max_vx ? d->vel.x : max_vx;
        }
    }
    CHECK(min_vx < -20.0f && max_vx > 20.0f);   /* fanned out both ways */

    /* A piece rises, peaks, then falls below where it started. */
    const float start_y = pool.items[0].pos.y;
    float peak_y = start_y;
    for (int i = 0; i < 60; i++) {
        debris_pool_update(&pool);
        peak_y = pool.items[0].pos.y < peak_y ? pool.items[0].pos.y : peak_y;
    }
    CHECK(peak_y < start_y - 10.0f);
    CHECK(pool.items[0].pos.y > start_y);
}

static void test_pieces_expire(void)
{
    DebrisPool pool;
    debris_pool_clear(&pool);
    debris_burst_tile(&pool, 1, 1, TILE_PRESENT);

    const int ticks = (int)(DEBRIS_LIFETIME * (float)TICKS_PER_SECOND) + 2;
    for (int i = 0; i < ticks; i++) {
        debris_pool_update(&pool);
    }
    CHECK(debris_pool_active_count(&pool) == 0);
}

static void test_full_pool_is_handled(void)
{
    DebrisPool pool;
    debris_pool_clear(&pool);

    int created = 0;
    for (int i = 0; i < MAX_DEBRIS; i++) {  /* far more than will fit */
        created += debris_burst_tile(&pool, 0, 0, TILE_PRESENT);
    }
    CHECK(created == MAX_DEBRIS);
    CHECK(debris_pool_active_count(&pool) == MAX_DEBRIS);
    CHECK(debris_burst_tile(&pool, 0, 0, TILE_PRESENT) == 0);
}

static void test_is_deterministic(void)
{
    DebrisPool a;
    DebrisPool b;
    debris_pool_clear(&a);
    debris_pool_clear(&b);
    debris_burst_tile(&a, 2, 2, TILE_PRESENT);
    debris_burst_tile(&b, 2, 2, TILE_PRESENT);
    for (int i = 0; i < 30; i++) {
        debris_pool_update(&a);
        debris_pool_update(&b);
    }
    for (int i = 0; i < MAX_DEBRIS; i++) {
        CHECK(a.items[i].pos.x == b.items[i].pos.x);
        CHECK(a.items[i].pos.y == b.items[i].pos.y);
    }
}

static void test_quarter_turns_stay_in_range(void)
{
    Debris d = { 0 };
    for (int i = -40; i <= 40; i++) {
        d.spin = (float)i * 0.7f;
        d.age = 0.9f;
        const int turns = debris_quarter_turns(&d);
        CHECK(turns >= 0 && turns <= 3);
    }
}

static void test_a_cane_that_breaks_into_a_full_pool_makes_what_fits(void)
{
    DebrisPool pool;
    debris_pool_clear(&pool);
    for (int i = 0; i < 100 && debris_pool_active_count(&pool) < MAX_DEBRIS; i++) {
        (void)debris_burst_tile(&pool, i % 20, 2, TILE_PRESENT);
    }
    CHECK(debris_pool_active_count(&pool) > MAX_DEBRIS - 4);
    const int before = debris_pool_active_count(&pool);
    const int made = debris_burst_cane(&pool, (Vec2){ 50.0f, 50.0f });
    CHECK(made >= 0 && before + made <= MAX_DEBRIS);
    CHECK(made < CANE_PIECE_ROWS * CANE_PIECE_COLS);    /* not all of it fitted */
}

void test_debris(void)
{
    test_burst_creates_every_piece();
    test_pieces_fly_up_spread_out_and_fall();
    test_pieces_expire();
    test_full_pool_is_handled();
    test_is_deterministic();
    test_quarter_turns_stay_in_range();
    test_a_cane_that_breaks_into_a_full_pool_makes_what_fits();
}
