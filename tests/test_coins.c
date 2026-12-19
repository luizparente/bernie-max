#include <math.h>

#include "items/coins.h"
#include "core/config.h"
#include "world/debris.h"
#include "ui/hud.h"
#include "player/player.h"
#include "test.h"
#include "world/tilemap.h"
#include "core/tuning.h"

/* A room of open air over a floor two tiles deep, a wall on each side. */
#define ROOM_COLS 40
#define ROOM_ROWS 14
#define FLOOR_TOP (12 * TILE_SIZE)

static void room(TileMap *map)
{
    CHECK(tilemap_init(map, ROOM_COLS, ROOM_ROWS));
    for (int col = 0; col < ROOM_COLS; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

/* A pool whose next burst is `wanted` coins (found by trying seeds). */
static void pool_giving(CoinPool *pool, int wanted)
{
    for (uint32_t seed = 1; seed < 5000; seed++) {
        coins_pool_clear(pool);
        pool->rng.state = seed * 2654435761u + 12345u;
        CoinPool probe = *pool;
        if (coins_burst(&probe, (Vec2){ 0.0f, 0.0f }) == wanted) {
            return;
        }
    }
    CHECK(false);
}

static void run(CoinPool *pool, const TileMap *map, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        coins_pool_update(pool, map);
    }
}

static const Coin *first_active(const CoinPool *pool)
{
    for (int i = 0; i < MAX_COINS; i++) {
        if (pool->items[i].active) {
            return &pool->items[i];
        }
    }
    return NULL;
}

static void test_a_present_gives_between_nought_and_five_coins(void)
{
    int seen[COIN_MAX_PER_PRESENT + 1] = { 0 };
    for (uint32_t seed = 1; seed <= 600; seed++) {
        CoinPool pool;
        coins_pool_clear(&pool);
        pool.rng.state = seed * 2654435761u + 1u;
        const int made = coins_burst(&pool, (Vec2){ 100.0f, 100.0f });
        CHECK(made >= 0 && made <= COIN_MAX_PER_PRESENT);
        CHECK(coins_pool_active_count(&pool) == made);
        if (made >= 0 && made <= COIN_MAX_PER_PRESENT) {
            seen[made]++;
        }
    }
    for (int n = 0; n <= COIN_MAX_PER_PRESENT; n++) {
        CHECK(seen[n] > 40);                    /* each about a sixth of the time */
    }
}

static void test_a_coin_is_half_as_tall_as_bernie(void)
{
    CHECK_NEAR(COIN_SIZE * 2.0f, PLAYER_HEIGHT, 0.001f);
    CoinPool pool;
    pool_giving(&pool, 1);
    CHECK(coins_burst(&pool, (Vec2){ 50.0f, 50.0f }) == 1);
    CHECK_NEAR(first_active(&pool)->body.size.x, COIN_SIZE, 0.001f);
    CHECK_NEAR(first_active(&pool)->body.size.y, COIN_SIZE, 0.001f);
}

static void test_the_coins_burst_out_in_a_fan_not_straight_down(void)
{
    CoinPool pool;
    pool_giving(&pool, 5);
    const Vec2 centre = { 200.0f, 150.0f };
    CHECK(coins_burst(&pool, centre) == 5);

    float lowest_vx = 1e9f;
    float highest_vx = -1e9f;
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &pool.items[i];
        if (!coin->active) {
            continue;
        }
        CHECK_NEAR(coin->body.pos.x + COIN_SIZE / 2.0f, centre.x, 2.1f);
        CHECK_NEAR(coin->body.pos.y + COIN_SIZE / 2.0f, centre.y, 2.1f);
        CHECK(coin->body.vel.y < -COIN_POP_SPEED_MIN * 0.45f);      /* thrown up */
        lowest_vx = fminf(lowest_vx, coin->body.vel.x);
        highest_vx = fmaxf(highest_vx, coin->body.vel.x);
    }
    CHECK(lowest_vx < -30.0f && highest_vx > 30.0f);                /* both ways */
    CHECK(highest_vx - lowest_vx > 100.0f);                         /* a real spread */
}

static void test_coins_fall_bounce_a_couple_of_times_and_lie_still(void)
{
    TileMap map;
    room(&map);
    CoinPool pool;
    pool_giving(&pool, 5);
    CHECK(coins_burst(&pool, (Vec2){ 320.0f, 150.0f }) == 5);

    run(&pool, &map, 5 * TICKS_PER_SECOND);
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &pool.items[i];
        if (!coin->active) {
            continue;
        }
        CHECK(coin->bounces >= 2 && coin->bounces <= 4);            /* a couple */
        CHECK(coin->resting);
        CHECK_NEAR(coin->body.pos.y + coin->body.size.y, (float)FLOOR_TOP, 0.01f);
        CHECK(coin->body.vel.x == 0.0f);
    }
    /* And there they stay: not a pixel of drift. */
    Coin before[MAX_COINS];
    for (int i = 0; i < MAX_COINS; i++) {
        before[i] = pool.items[i];
    }
    run(&pool, &map, 3 * TICKS_PER_SECOND);
    for (int i = 0; i < MAX_COINS; i++) {
        if (before[i].active) {
            CHECK(pool.items[i].body.pos.x == before[i].body.pos.x);
            CHECK(pool.items[i].body.pos.y == before[i].body.pos.y);
        }
    }
    tilemap_free(&map);
}

static void test_each_bounce_is_lower_than_the_last(void)
{
    TileMap map;
    room(&map);
    CoinPool pool;
    pool_giving(&pool, 1);
    CHECK(coins_burst(&pool, (Vec2){ 320.0f, 150.0f }) == 1);

    float peaks[8];
    int peak_count = 0;
    float highest = 1e9f;
    bool rising = false;
    for (int i = 0; i < 4 * TICKS_PER_SECOND && peak_count < 8; i++) {
        coins_pool_update(&pool, &map);
        const Coin *coin = first_active(&pool);
        if (coin->body.vel.y < 0.0f) {
            rising = true;
            highest = fminf(highest, coin->body.pos.y);
        } else if (rising) {                    /* it has passed the top of an arc */
            peaks[peak_count++] = (float)FLOOR_TOP - highest;
            rising = false;
            highest = 1e9f;
        }
    }
    CHECK(peak_count >= 3);
    for (int i = 1; i < peak_count; i++) {
        CHECK(peaks[i] < peaks[i - 1]);
    }
    CHECK(peaks[0] > 50.0f);                    /* the first throw is a big one */
    tilemap_free(&map);
}

static void test_a_coin_keeps_spinning_until_it_is_gone(void)
{
    TileMap map;
    room(&map);
    CoinPool pool;
    pool_giving(&pool, 1);
    CHECK(coins_burst(&pool, (Vec2){ 320.0f, 150.0f }) == 1);
    run(&pool, &map, 3 * TICKS_PER_SECOND);
    const Coin *coin = first_active(&pool);
    CHECK(coin->resting);

    /* Lying there it still turns: at COIN_SPIN_REST turns a second, to the end.
     * (It has been down 3 seconds; it is taken away at 12.5.) */
    for (int second = 0; second < 6; second++) {
        const float start = coin->spin;
        run(&pool, &map, TICKS_PER_SECOND);
        CHECK(coin->active);
        CHECK_NEAR(fabsf(coin->spin - start), COIN_SPIN_REST, 0.05f);
    }
    /* ...and so, through the blinking (at 10 s). */
    run(&pool, &map, TICKS_PER_SECOND * 3 / 2);
    CHECK(coin_is_blinking(coin));
    const float start = coin->spin;
    run(&pool, &map, TICKS_PER_SECOND);
    CHECK(coin->active);
    CHECK_NEAR(fabsf(coin->spin - start), COIN_SPIN_REST, 0.05f);

    /* The turn it is shown at changes from tick to tick. */
    float frames_seen = 0.0f;
    float last = coin_turn(coin);
    for (int i = 0; i < 25 && coin->active; i++) {
        coins_pool_update(&pool, &map);
        const float now = coin_turn(coin);
        frames_seen += now != last ? 1.0f : 0.0f;
        last = now;
    }
    CHECK(frames_seen >= 24.0f);
    tilemap_free(&map);
}

static void test_a_coin_stays_ten_seconds_then_blinks_and_goes(void)
{
    TileMap map;
    room(&map);
    CoinPool pool;
    pool_giving(&pool, 1);
    CHECK(coins_burst(&pool, (Vec2){ 320.0f, 150.0f }) == 1);
    const Coin *coin = first_active(&pool);

    /* Ten seconds shown all the time. */
    int tick = 0;
    while (tick < 20 * TICKS_PER_SECOND) {
        coins_pool_update(&pool, &map);
        tick++;
        if (coin_is_blinking(coin)) {
            break;
        }
        CHECK(coin->active && coin_is_shown(coin));
    }
    CHECK(tick >= (int)(COIN_STAY_TIME * (float)TICKS_PER_SECOND) - 1);
    CHECK(tick <= (int)(COIN_STAY_TIME * (float)TICKS_PER_SECOND) + 1);
    /* Then it blinks, on and off, faster and faster, until it is gone. */
    int toggles_first = 0;
    int toggles_last = 0;
    bool was_shown = true;
    int blink_ticks = 0;
    while (coin->active && blink_ticks < 20 * TICKS_PER_SECOND) {
        coins_pool_update(&pool, &map);
        blink_ticks++;
        if (!coin->active) {
            break;
        }
        CHECK(coin_is_blinking(coin));
        const bool shown = coin_is_shown(coin);
        if (shown != was_shown) {
            if (coin->age < COIN_STAY_TIME + COIN_BLINK_TIME / 2.0f) {
                toggles_first++;
            } else {
                toggles_last++;
            }
        }
        was_shown = shown;
    }
    CHECK(!coin->active);
    CHECK(toggles_first >= 4);
    CHECK(toggles_last > toggles_first);                /* quickening */
    CHECK_NEAR((float)(tick + blink_ticks) / (float)TICKS_PER_SECOND,
               COIN_STAY_TIME + COIN_BLINK_TIME, 0.1f);
    tilemap_free(&map);
}

static void test_a_coin_is_taken_by_touching_it_and_only_once(void)
{
    TileMap map;
    room(&map);
    CoinPool pool;
    pool_giving(&pool, 3);
    CHECK(coins_burst(&pool, (Vec2){ 320.0f, 150.0f }) == 3);
    run(&pool, &map, 4 * TICKS_PER_SECOND);

    const Rect nowhere = { 10.0f, 10.0f, 12.0f, 22.0f };
    CHECK(coins_collect(&pool, nowhere) == 0);

    /* A body as big as the room touches them all: each counts once. */
    const Rect everything = { 0.0f, 0.0f, (float)(ROOM_COLS * TILE_SIZE),
                              (float)(ROOM_ROWS * TILE_SIZE) };
    CHECK(coins_collect(&pool, everything) == 3);
    CHECK(coins_collect(&pool, everything) == 0);
    for (int i = 0; i < MAX_COINS; i++) {
        CHECK(!pool.items[i].active || pool.items[i].taken);
    }
    CHECK(coins_pool_active_count(&pool) == 3);         /* seen taken for one tick... */
    coins_pool_update(&pool, &map);
    CHECK(coins_pool_active_count(&pool) == 0);         /* ...then gone */
    tilemap_free(&map);
}

static void test_a_fresh_coin_cannot_be_taken_at_once(void)
{
    CoinPool pool;
    pool_giving(&pool, 4);
    const Vec2 at = { 100.0f, 100.0f };
    CHECK(coins_burst(&pool, at) == 4);
    const Rect on_it = { at.x - 20.0f, at.y - 20.0f, 40.0f, 40.0f };
    CHECK(coins_collect(&pool, on_it) == 0);            /* let it be seen leaving */
    TileMap map;
    room(&map);
    CoinPool dropped = pool;
    run(&dropped, &map, (int)(COIN_PICKUP_DELAY * TICKS_PER_SECOND) + 1);
    const Rect all = { 0.0f, 0.0f, 640.0f, 224.0f };
    CHECK(coins_collect(&dropped, all) == 4);
    tilemap_free(&map);
}

static void test_coins_stay_in_the_world(void)
{
    TileMap map;
    room(&map);
    /* Thrown from beside the left wall: they bounce off it, none lost into it. */
    for (uint32_t seed = 1; seed <= 40; seed++) {
        CoinPool pool;
        coins_pool_clear(&pool);
        pool.rng.state = seed;
        (void)coins_burst(&pool, (Vec2){ 14.0f, 150.0f });
        for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
            coins_pool_update(&pool, &map);
            for (int k = 0; k < MAX_COINS; k++) {
                const Coin *coin = &pool.items[k];
                if (coin->active) {
                    CHECK(coin->body.pos.x >= -0.01f);
                    CHECK(coin->body.pos.y + coin->body.size.y <= (float)FLOOR_TOP + 0.01f);
                }
            }
        }
    }
    tilemap_free(&map);

    /* Over a pit one falls out of the world and is forgotten. */
    TileMap pit;
    room(&pit);
    for (int col = 0; col < ROOM_COLS; col++) {
        tilemap_set(&pit, col, 12, TILE_EMPTY);
        tilemap_set(&pit, col, 13, TILE_EMPTY);
    }
    CoinPool pool;
    pool_giving(&pool, 2);
    CHECK(coins_burst(&pool, (Vec2){ 320.0f, 150.0f }) == 2);
    run(&pool, &pit, 3 * TICKS_PER_SECOND);
    CHECK(coins_pool_active_count(&pool) == 0);
    tilemap_free(&pit);
}

static void test_coins_are_deterministic_and_the_pool_can_fill(void)
{
    TileMap map;
    room(&map);
    CoinPool a;
    CoinPool b;
    coins_pool_clear(&a);
    coins_pool_clear(&b);
    for (int i = 0; i < 6; i++) {
        (void)coins_burst(&a, (Vec2){ 100.0f + (float)i, 100.0f });
        (void)coins_burst(&b, (Vec2){ 100.0f + (float)i, 100.0f });
    }
    run(&a, &map, 200);
    run(&b, &map, 200);
    for (int i = 0; i < MAX_COINS; i++) {
        CHECK(a.items[i].active == b.items[i].active);
        CHECK(a.items[i].body.pos.x == b.items[i].body.pos.x);
        CHECK(a.items[i].body.pos.y == b.items[i].body.pos.y);
    }

    /* A full pool makes fewer; it never overruns. */
    CoinPool full;
    coins_pool_clear(&full);
    for (int i = 0; i < MAX_COINS; i++) {
        full.items[i].active = true;
    }
    full.items[5].active = false;
    pool_giving(&a, 5);
    full.rng = a.rng;
    CHECK(coins_burst(&full, (Vec2){ 0.0f, 0.0f }) == 1);
    CHECK(coins_pool_active_count(&full) == MAX_COINS);
    tilemap_free(&map);
}

static void test_the_present_log_notes_where_presents_break(void)
{
    DebrisPool pool;
    debris_pool_clear(&pool);
    Vec2 out[DEBRIS_PRESENT_LOG];
    CHECK(debris_take_present_breaks(&pool, out, DEBRIS_PRESENT_LOG) == 0);

    CHECK(debris_burst_tile(&pool, 4, 5, TILE_PRESENT) > 0);
    CHECK(debris_burst_tile(&pool, 6, 7, TILE_BRICK) > 0);         /* not a present */
    CHECK(debris_burst_tile(&pool, 8, 9, TILE_PRESENT) > 0);
    const int taken = debris_take_present_breaks(&pool, out, DEBRIS_PRESENT_LOG);
    CHECK(taken == 2);
    CHECK_NEAR(out[0].x, 4.5f * TILE_SIZE, 0.001f);
    CHECK_NEAR(out[0].y, 5.5f * TILE_SIZE, 0.001f);
    CHECK_NEAR(out[1].x, 8.5f * TILE_SIZE, 0.001f);
    CHECK(debris_take_present_breaks(&pool, out, DEBRIS_PRESENT_LOG) == 0);   /* forgotten */

    /* A small cup takes some and forgets the rest. */
    debris_pool_clear(&pool);
    for (int i = 0; i < 3; i++) {
        (void)debris_burst_tile(&pool, i, 3, TILE_PRESENT);
    }
    CHECK(debris_take_present_breaks(&pool, out, 2) == 2);
    CHECK(debris_take_present_breaks(&pool, out, 2) == 0);
}

static void test_the_money_counter_sits_in_the_top_right_corner(void)
{
    const int view_w = 480;
    const HudMoney zero = hud_money_layout(view_w, 0, 2);
    const HudMoney many = hud_money_layout(view_w, 12345, 2);
    CHECK(zero.digits == 1 && many.digits == 5);
    CHECK(zero.x + zero.width == view_w - HUD_MARGIN);          /* flush right */
    CHECK(many.x + many.width == view_w - HUD_MARGIN);
    CHECK(zero.y == HUD_MARGIN && many.y == HUD_MARGIN);        /* flush top */
    CHECK(many.width > zero.width);                             /* it grows leftward */
    CHECK(many.width - zero.width == 4 * (HUD_GLYPH_W + 1) * 2);
    CHECK(many.dollar_x < many.number_x);                       /* "$" first */
    CHECK(many.number_x + many.digits * (HUD_GLYPH_W + 1) * 2 - 2 == view_w - HUD_MARGIN);
    CHECK(zero.dollar_cy > zero.y && zero.dollar_cy < zero.y + zero.height);
    CHECK(hud_digits(9) == 1 && hud_digits(10) == 2 && hud_digits(99999) == 5 &&
          hud_digits(-4) == 1);

    /* Half as big as it first was, and a half bigger again when it swells. */
    const HudMoney usual = hud_money_layout(view_w, 7, HUD_SCALE);
    const HudMoney swollen = hud_money_layout(view_w, 7, HUD_SWELL);
    CHECK(usual.height == 7);
    CHECK(swollen.width > usual.width && swollen.height > usual.height);
    CHECK(swollen.x + swollen.width == view_w - HUD_MARGIN);        /* still flush right */
    CHECK_NEAR((float)swollen.width / (float)usual.width, HUD_SWELL, 0.1f);
}

/* The user, 2026-12-18: coins popping out in the underground gallery "entered" the ceiling and stayed in it. */
static void test_a_coin_never_lives_inside_solid_ground(void)
{
    TileMap map;
    room(&map);
    for (int col = 0; col < ROOM_COLS; col++) {                         /* a low gallery: a slab of two tiles, 3 tiles of air under it, then the floor */
        tilemap_set(&map, col, 5, TILE_GROUND);
        tilemap_set(&map, col, 6, TILE_GROUND);
    }
    const float slab_bottom = 7.0f * TILE_SIZE;
    const float lowest = (float)FLOOR_TOP - 22.0f;

    /* a burst called for in the slab starts under it */
    const Vec2 start = coins_free_centre(&map, (Vec2){ 100.0f, slab_bottom - 20.0f }, lowest);
    CHECK(start.y >= slab_bottom + COIN_SIZE / 2.0f - 1.0f);
    CHECK(!tilemap_rect_is_blocked(&map, (Rect){ start.x - COIN_SIZE / 2.0f, start.y - COIN_SIZE / 2.0f, COIN_SIZE, COIN_SIZE }));
    const Vec2 clear = coins_free_centre(&map, (Vec2){ 100.0f, slab_bottom + 30.0f }, lowest);         /* in the air already: untouched */
    CHECK_NEAR(clear.y, slab_bottom + 30.0f, 0.001f);
    const Vec2 capped = coins_free_centre(&map, (Vec2){ 100.0f, 6.0f * TILE_SIZE }, 6.0f * TILE_SIZE + 3.0f);   /* never lower than asked */
    CHECK_NEAR(capped.y, 6.0f * TILE_SIZE + 3.0f, 0.001f);

    /* ...and a thousand coins thrown up from there never rest in it, tick after tick */
    CoinPool pool;
    coins_pool_clear(&pool);
    bool inside = false;
    for (int burst = 0; burst < 40; burst++) {
        (void)coins_burst(&pool, start);
        for (int t = 0; t < 200; t++) {
            coins_pool_update(&pool, &map);
            for (int i = 0; i < MAX_COINS; i++) {
                const Coin *coin = &pool.items[i];
                inside = inside || (coin->active && tilemap_rect_is_blocked(&map, body_rect(&coin->body)));
            }
        }
    }
    CHECK(!inside);

    /* a coin that is put inside the slab anyway is pushed down out of it... */
    coins_pool_clear(&pool);
    pool.items[0] = (Coin){ .active = true, .body = { .pos = { 100.0f, 5.0f * TILE_SIZE + 4.0f }, .size = { COIN_SIZE, COIN_SIZE } } };
    coins_pool_update(&pool, &map);
    CHECK(pool.items[0].active);
    CHECK(!tilemap_rect_is_blocked(&map, body_rect(&pool.items[0].body)));
    CHECK(pool.items[0].body.pos.y >= slab_bottom - 1.0f);

    /* ...and one that cannot get out (ground all the way down) is removed, not left showing in it */
    TileMap solid;
    CHECK(tilemap_init(&solid, 4, 20));
    for (int row = 0; row < 20; row++) {
        for (int col = 0; col < 4; col++) {
            tilemap_set(&solid, col, row, TILE_GROUND);
        }
    }
    coins_pool_clear(&pool);
    pool.items[0] = (Coin){ .active = true, .body = { .pos = { 20.0f, 20.0f }, .size = { COIN_SIZE, COIN_SIZE } } };
    coins_pool_update(&pool, &solid);
    coins_pool_update(&pool, &solid);
    CHECK(!pool.items[0].active);
    tilemap_free(&solid);
    tilemap_free(&map);
}

void test_coins(void)
{
    test_a_coin_never_lives_inside_solid_ground();
    test_a_present_gives_between_nought_and_five_coins();
    test_a_coin_is_half_as_tall_as_bernie();
    test_the_coins_burst_out_in_a_fan_not_straight_down();
    test_coins_fall_bounce_a_couple_of_times_and_lie_still();
    test_each_bounce_is_lower_than_the_last();
    test_a_coin_keeps_spinning_until_it_is_gone();
    test_a_coin_stays_ten_seconds_then_blinks_and_goes();
    test_a_coin_is_taken_by_touching_it_and_only_once();
    test_a_fresh_coin_cannot_be_taken_at_once();
    test_coins_stay_in_the_world();
    test_coins_are_deterministic_and_the_pool_can_fill();
    test_the_present_log_notes_where_presents_break();
    test_the_money_counter_sits_in_the_top_right_corner();
}
