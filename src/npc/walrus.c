/*
 * walrus.c - The Walrus Bruisers of Arctic Falls (see walrus.h).
 */
#include "npc/walrus.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define WALRUS_STREAM 0x3A1B05C0u
#define WALRUS_VARIANTS 2
#define WALRUS_ACCEL 300.0f

void walruses_clear(WalrusField *walruses)
{
    memset(walruses, 0, sizeof *walruses);
}

bool walruses_add(WalrusField *walruses, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_WALRUSES; i++) {
        Walrus *walrus = &walruses->items[i];
        if (walrus->active) {
            continue;
        }
        memset(walrus, 0, sizeof *walrus);
        walrus->active = true;
        walrus->state = WALRUS_PLODDING;
        walrus->facing = (int)facing;
        walrus->hits_left = WALRUS_HITS;
        walrus->variant = (int)(rng_hash(seed ^ WALRUS_STREAM) % (uint32_t)WALRUS_VARIANTS);
        walrus->body.size = (Vec2){ WALRUS_WIDTH, WALRUS_HEIGHT };
        walrus->body.pos = (Vec2){ feet.x - WALRUS_WIDTH / 2.0f, feet.y - WALRUS_HEIGHT };
        walrus->home_x = feet.x;
        walrus->next_step = WALRUS_STEP_PX;
        return true;
    }
    return false;
}

Rect walrus_rect(const Walrus *walrus)
{
    return body_rect(&walrus->body);
}

int walruses_place(WalrusField *walruses, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    walruses_clear(walruses);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ WALRUS_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, WALRUS_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_WALRUSES) {
        int row;
        if (!bone_walk_spot(map, col, WALRUS_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (walruses_add(walruses, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, WALRUS_GAP_MIN_COLS, WALRUS_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

static float centre_x(const Walrus *walrus)
{
    return walrus->body.pos.x + walrus->body.size.x / 2.0f;
}

static float feet_y(const Walrus *walrus)
{
    return walrus->body.pos.y + walrus->body.size.y;
}

static bool floor_toward(const TileMap *map, const Walrus *walrus, int dir)
{
    const Body *body = &walrus->body;
    const float x = dir > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    return tilemap_rect_is_blocked(map, (Rect){ x, feet_y(walrus) + 1.0f, 2.0f, 2.0f });
}

static bool floor_ahead(const TileMap *map, const Walrus *walrus)
{
    return floor_toward(map, walrus, walrus->facing);
}

static bool move(Walrus *walrus, const TileMap *map, float target)
{
    Body *body = &walrus->body;
    body->vel.x = approachf(body->vel.x, target, WALRUS_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    return (contacts.left && walrus->facing < 0) || (contacts.right && walrus->facing > 0);
}

static void plod(Walrus *walrus, const TileMap *map, Rect him)
{
    const float across = (him.x + him.w / 2.0f) - centre_x(walrus);
    if (fabsf(across) <= WALRUS_SIGHT_PX && fabsf((him.y + him.h) - feet_y(walrus)) <= WALRUS_SIGHT_UP_PX) {
        walrus->facing = across < 0.0f ? -1 : 1;
        walrus->state = WALRUS_REARING;
        walrus->timer = 0.0f;
        walrus->events |= WALRUS_EVENT_REAR;
        return;
    }
    if ((centre_x(walrus) - walrus->home_x) * (float)walrus->facing > WALRUS_PATROL_PX || !floor_ahead(map, walrus)) {
        walrus->facing = -walrus->facing;
    }
    if (move(walrus, map, (float)walrus->facing * WALRUS_SPEED)) {
        walrus->facing = -walrus->facing;
    }
    walrus->walk_distance += fabsf(walrus->body.vel.x) * TICK_DT;
    if (walrus->walk_distance >= walrus->next_step) {
        walrus->next_step += WALRUS_STEP_PX;
        walrus->events |= WALRUS_EVENT_STEP;
    }
}

static void rear(Walrus *walrus, const TileMap *map)
{
    (void)move(walrus, map, 0.0f);
    walrus->timer += TICK_DT;
    if (walrus->timer >= WALRUS_REAR_TIME) {
        walrus->state = WALRUS_SLAMMING;
        walrus->timer = 0.0f;
        walrus->events |= WALRUS_EVENT_SLAM;
    }
}

static void slam(Walrus *walrus, const TileMap *map)
{
    (void)move(walrus, map, 0.0f);
    walrus->state = WALRUS_RECOVERING;                      /* the slam is the one tick of its event; the squash is in the pose */
    walrus->timer = 0.0f;
}

static void recover(Walrus *walrus, const TileMap *map)
{
    (void)move(walrus, map, 0.0f);
    walrus->timer += TICK_DT;
    if (walrus->timer >= WALRUS_RECOVER_TIME) {
        walrus->state = WALRUS_PLODDING;
        walrus->home_x = centre_x(walrus);
    }
}

static void reel(Walrus *walrus, const TileMap *map)
{
    if (walrus->body.vel.x != 0.0f && !floor_toward(map, walrus, walrus->body.vel.x > 0.0f ? 1 : -1)) {
        walrus->body.vel.x = 0.0f;                          /* the shove stops at the edge of its floor: it is thrown back, not into the water */
    }
    (void)move(walrus, map, 0.0f);
    walrus->timer += TICK_DT;
    if (walrus->timer >= WALRUS_STUN_TIME) {
        walrus->state = WALRUS_PLODDING;
    }
}

static void update_one(Walrus *walrus, const TileMap *map, FlingScreen screen, Rect him)
{
    walrus->events = 0;
    bool thawed = false;
    if (walrus->state != WALRUS_FLUNG && freeze_tick(&walrus->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        walrus->events |= WALRUS_EVENT_THAWED;
    }
    switch (walrus->state) {
    case WALRUS_PLODDING:
        plod(walrus, map, him);
        break;
    case WALRUS_REARING:
        rear(walrus, map);
        break;
    case WALRUS_SLAMMING:
        slam(walrus, map);
        break;
    case WALRUS_RECOVERING:
        recover(walrus, map);
        break;
    case WALRUS_STUNNED:
        reel(walrus, map);
        break;
    case WALRUS_FLUNG:
    default:
        walrus->active = fling_step(&walrus->body, &walrus->timer, screen);
        break;
    }
}

void walruses_update(WalrusField *walruses, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_WALRUSES; i++) {
        if (walruses->items[i].active) {
            update_one(&walruses->items[i], map, walruses->screen, him);
        }
    }
}

static bool can_be_hit(const Walrus *walrus, Rect area)
{
    return walrus->active && walrus->state != WALRUS_FLUNG && walrus->state != WALRUS_STUNNED && rect_overlaps(walrus_rect(walrus), area);
}

int walruses_strike(WalrusField *walruses, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_WALRUSES; i++) {
        Walrus *walrus = &walruses->items[i];
        if (!can_be_hit(walrus, area)) {
            continue;
        }
        count++;
        walrus->hits_left--;
        walrus->timer = 0.0f;
        walrus->frozen = 0.0f;
        walrus->facing = dir < 0 ? 1 : -1;                  /* a blow turns it to face the way it came from */
        if (walrus->hits_left > 0) {
            walrus->state = WALRUS_STUNNED;
            walrus->body.vel.x = (dir < 0 ? -1.0f : 1.0f) * WALRUS_KNOCK_SPEED;        /* thrown back a little, away from the blow */
            walrus->events |= WALRUS_EVENT_HURT;
            continue;
        }
        walrus->state = WALRUS_FLUNG;
        walrus->facing = dir < 0 ? -1 : 1;
        walrus->body.vel = fling_launch(centre_x(walrus), walrus->facing, walruses->screen);
        walrus->events |= WALRUS_EVENT_STRUCK;
    }
    return count;
}

int walruses_freeze(WalrusField *walruses, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_WALRUSES; i++) {
        Walrus *walrus = &walruses->items[i];
        if (can_be_hit(walrus, area) && freeze_start(&walrus->frozen)) {
            walrus->events |= WALRUS_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int walruses_touching(const WalrusField *walruses, Rect body)
{
    for (int i = 0; i < MAX_WALRUSES; i++) {
        const Walrus *walrus = &walruses->items[i];
        if (walrus->active && walrus->state != WALRUS_FLUNG && walrus->state != WALRUS_STUNNED && walrus->frozen <= 0.0f && rect_overlaps(walrus_rect(walrus), body)) {
            return i;
        }
    }
    return -1;
}

int walruses_count(const WalrusField *walruses)
{
    int count = 0;
    for (int i = 0; i < MAX_WALRUSES; i++) {
        count += walruses->items[i].active ? 1 : 0;
    }
    return count;
}

WalrusPose walrus_pose(const Walrus *walrus)
{
    WalrusPose pose = { 0.0f, 0.0f, 0.0f, 0.0f, freeze_amount(walrus->frozen) };
    switch (walrus->state) {
    case WALRUS_REARING:
        pose.rear = clampf(walrus->timer / (WALRUS_REAR_TIME * 0.6f), 0.0f, 1.0f);
        break;
    case WALRUS_RECOVERING:
        pose.slam = clampf(1.0f - walrus->timer / (WALRUS_RECOVER_TIME * 0.5f), 0.0f, 1.0f);
        break;
    case WALRUS_STUNNED:
        pose.stun = clampf(1.0f - walrus->timer / WALRUS_STUN_TIME, 0.0f, 1.0f);
        break;
    case WALRUS_FLUNG:
        pose.legs = 1.0f;
        break;
    case WALRUS_PLODDING:
    case WALRUS_SLAMMING:
    default:
        if (walrus->frozen <= 0.0f) {
            pose.legs = sinf(walrus->walk_distance * 6.2831853f / (2.0f * WALRUS_STEP_PX));
        }
        break;
    }
    return pose;
}
