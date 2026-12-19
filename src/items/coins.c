#include "items/coins.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"

#define RNG_SEED 0x7C01C0DEu
#define DEG_TO_RAD 0.017453293f

void coins_pool_clear(CoinPool *pool)
{
    *pool = (CoinPool){ .rng = { RNG_SEED } };      /* all slots inactive */
}

static Coin *find_free_slot(CoinPool *pool)
{
    for (int i = 0; i < MAX_COINS; i++) {
        if (!pool->items[i].active) {
            return &pool->items[i];
        }
    }
    return NULL;
}

int coins_burst(CoinPool *pool, Vec2 centre)
{
    const int wanted = rng_range(&pool->rng, 0, COIN_MAX_PER_PRESENT);
    int made = 0;

    for (int k = 0; k < wanted; k++) {
        Coin *coin = find_free_slot(pool);
        if (coin == NULL) {
            break;
        }
        /* The fan: each coin has its own share of it (so they never all go the
         * same way), with a jitter, and its own speed. */
        const float share = wanted == 1 ? 0.5f
                                        : (float)k / (float)(wanted - 1);
        const float slot = (share - 0.5f) * 2.0f;                   /* -1 .. +1 */
        const float lean = (slot * 0.85f +
                            rng_float(&pool->rng, -0.25f, 0.25f)) * COIN_FAN_DEGREES;
        const float speed = rng_float(&pool->rng, COIN_POP_SPEED_MIN,
                                      COIN_POP_SPEED_MAX);
        const float sideways = sinf(lean * DEG_TO_RAD) /
                               sinf(COIN_FAN_DEGREES * DEG_TO_RAD);

        *coin = (Coin){ 0 };
        coin->active = true;
        coin->body.size = (Vec2){ COIN_SIZE, COIN_SIZE };
        coin->body.pos = (Vec2){ centre.x - COIN_SIZE / 2.0f +
                                     rng_float(&pool->rng, -2.0f, 2.0f),
                                 centre.y - COIN_SIZE / 2.0f +
                                     rng_float(&pool->rng, -2.0f, 2.0f) };
        coin->body.vel.x = sideways * COIN_SIDE_SPEED *
                           rng_float(&pool->rng, 0.8f, 1.3f);
        coin->body.vel.y = -speed * cosf(lean * DEG_TO_RAD) * 0.5f - speed * 0.5f;
        coin->spin = rng_float(&pool->rng, 0.0f, 1.0f);
        coin->spin_dir = rng_percent(&pool->rng, 50) ? 1.0f : -1.0f;
        made++;
    }
    return made;
}

Vec2 coins_free_centre(const TileMap *map, Vec2 centre, float lowest_y)
{
    while (centre.y < lowest_y &&
           tilemap_rect_is_blocked(map, (Rect){ centre.x - COIN_SIZE / 2.0f, centre.y - COIN_SIZE / 2.0f, COIN_SIZE, COIN_SIZE })) {
        centre.y += 1.0f;
    }
    return centre;
}

/* Out of the ground it is in, downward (a ceiling is above a coin, never below it); false when there is no way out. */
static bool unstick(Body *body, const TileMap *map)
{
    float moved = 0.0f;
    while (tilemap_rect_is_blocked(map, body_rect(body))) {
        if (moved >= COIN_UNSTICK_MAX_PX) {
            return false;
        }
        body->pos.y += 1.0f;
        moved += 1.0f;
    }
    if (moved > 0.0f) {
        body->vel.y = 0.0f;
    }
    return true;
}

static void update_one(Coin *coin, const TileMap *map)
{
    coin->age += TICK_DT;
    Body *body = &coin->body;
    if (!unstick(body, map)) {
        coin->age = COIN_STAY_TIME + COIN_BLINK_TIME;    /* (gone next tick, as one that timed out: never shown stuck) */
        return;
    }
    body->vel.y += GRAVITY * TICK_DT;
    const Vec2 arriving = body->vel;

    const Contacts contacts = physics_move(map, body, TICK_DT);
    coin->resting = false;
    if (contacts.bottom) {
        if (arriving.y > COIN_REST_SPEED) {
            body->vel.y = -arriving.y * COIN_BOUNCE;
            body->vel.x = arriving.x * COIN_SKID;
            coin->bounces++;
        } else {
            coin->resting = true;
            body->vel.x *= COIN_ROLL_DAMP;
            if (fabsf(body->vel.x) < 3.0f) {
                body->vel.x = 0.0f;
            }
        }
    }
    if (contacts.left || contacts.right) {
        body->vel.x = -arriving.x * 0.45f;
    }
    coin->spin += coin->spin_dir * TICK_DT *
                  (coin->resting ? COIN_SPIN_REST : COIN_SPIN_AIR);
}

void coins_pool_update(CoinPool *pool, const TileMap *map)
{
    for (int i = 0; i < MAX_COINS; i++) {
        Coin *coin = &pool->items[i];
        if (!coin->active) {
            continue;
        }
        if (coin->taken || coin->age >= COIN_STAY_TIME + COIN_BLINK_TIME ||
            coin->body.pos.y > tilemap_pixel_height(map) + 32.0f) {
            coin->active = false;
            continue;
        }
        update_one(coin, map);
    }
}

int coins_collect(CoinPool *pool, Rect body)
{
    int count = 0;
    for (int i = 0; i < MAX_COINS; i++) {
        Coin *coin = &pool->items[i];
        if (!coin->active || coin->taken || coin->age < COIN_PICKUP_DELAY) {
            continue;
        }
        const Rect box = { coin->body.pos.x - 1.0f, coin->body.pos.y - 1.0f,
                           coin->body.size.x + 2.0f, coin->body.size.y + 2.0f };
        if (rect_overlaps(box, body)) {
            coin->taken = true;
            count++;
        }
    }
    return count;
}

bool coin_is_blinking(const Coin *coin)
{
    return coin->age >= COIN_STAY_TIME;
}

bool coin_is_shown(const Coin *coin)
{
    if (!coin_is_blinking(coin)) {
        return true;
    }
    /* On and off, from 6 a second to 14: the phase is the integral of that. */
    const float t = coin->age - COIN_STAY_TIME;
    const float phase = 6.0f * t + 4.0f * t * t / COIN_BLINK_TIME;
    return phase - floorf(phase) < 0.5f;
}

float coin_turn(const Coin *coin)
{
    const float turn = coin->spin - floorf(coin->spin);
    return turn;
}

int coins_pool_active_count(const CoinPool *pool)
{
    int count = 0;
    for (int i = 0; i < MAX_COINS; i++) {
        count += pool->items[i].active ? 1 : 0;
    }
    return count;
}
