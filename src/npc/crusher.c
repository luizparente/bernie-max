/*
 * crusher.[ch] - The Candy Cane Crushers of Gingerbread Village (see crusher.h).
 */
#include "npc/crusher.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define CRUSHER_STREAM 0xC4A9E5D1u

void crushers_clear(CrusherField *crushers)
{
    memset(crushers, 0, sizeof *crushers);
}

bool crushers_add(CrusherField *crushers, Vec2 feet, Facing facing)
{
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        Crusher *crusher = &crushers->items[i];
        if (crusher->active) {
            continue;
        }
        memset(crusher, 0, sizeof *crusher);
        crusher->active = true;
        crusher->state = CRUSHER_CROUCHING;
        crusher->facing = (int)facing;
        crusher->hp = CRUSHER_HP;
        crusher->body.size = (Vec2){ CRUSHER_WIDTH, CRUSHER_HEIGHT };
        crusher->body.pos = (Vec2){ feet.x - CRUSHER_WIDTH / 2.0f, feet.y - CRUSHER_HEIGHT };
        crusher->home_x = feet.x;
        return true;
    }
    return false;
}

Rect crusher_rect(const Crusher *crusher)
{
    return body_rect(&crusher->body);
}

/* ---- Placement ---------------------------------------------------------- */

static int street_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

static bool spot_is_good(const TileMap *map, int col, int *surface)
{
    const int row = street_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -2; dc <= 2; dc++) {
        if (street_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= CRUSHER_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    for (int dc = -CRUSHER_BANK_COLS; dc <= CRUSHER_BANK_COLS; dc++) {       /* a pit near: it guards the way over */
        if (street_row(map, col + dc) < 0 && col + dc >= 0 && col + dc < map->cols) {
            *surface = row;
            return true;
        }
    }
    return false;
}

int crushers_place(CrusherField *crushers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    crushers_clear(crushers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ CRUSHER_STREAM));
    int placed = 0;
    int col = first_col;
    while (col <= last_col && placed < MAX_CRUSHERS) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (crushers_add(crushers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, CRUSHER_GAP_MIN_COLS, CRUSHER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float centre_x(const Crusher *crusher)
{
    return crusher->body.pos.x + crusher->body.size.x / 2.0f;
}

static float feet_y(const Crusher *crusher)
{
    return crusher->body.pos.y + crusher->body.size.y;
}

/* Is there firm street under the point where a hop of `drift` px a second would bring it down? */
static bool floor_under(const TileMap *map, const Crusher *crusher, float drift)
{
    const float flight = 2.0f * CRUSHER_HOP_SPEED / GRAVITY;
    const float x = centre_x(crusher) + drift * flight;
    return tilemap_rect_is_blocked(map, (Rect){ x - 3.0f, feet_y(crusher) + 1.0f, 6.0f, 2.0f });
}

static void add_shock(CrusherField *crushers, float x, float y, int dir)
{
    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        if (!crushers->shocks[i].active) {
            crushers->shocks[i] = (Shockwave){ true, x, y, dir, 0.0f };
            return;
        }
    }
}

static void hop(Crusher *crusher, const TileMap *map, float target_x)
{
    const float dx = target_x - centre_x(crusher);
    const bool sees = fabsf(dx) <= CRUSHER_SIGHT_PX;
    if (sees) {
        crusher->facing = dx < 0.0f ? -1 : 1;
    } else if ((centre_x(crusher) - crusher->home_x) * (float)crusher->facing > CRUSHER_PATROL_RADIUS_PX) {
        crusher->facing = -crusher->facing;
    }
    float drift = (float)crusher->facing * CRUSHER_HOP_DRIFT;
    if (!floor_under(map, crusher, drift)) {
        drift = 0.0f;                                   /* never hops off a bank */
    }
    crusher->body.vel = (Vec2){ drift, -CRUSHER_HOP_SPEED };
    crusher->state = CRUSHER_HOPPING;
    crusher->timer = 0.0f;
    crusher->events |= CRUSHER_EVENT_HOP;
}

static void update_one(CrusherField *crushers, Crusher *crusher, const TileMap *map, float target_x)
{
    crusher->events = 0;
    crusher->flash = maxf(crusher->flash - TICK_DT, 0.0f);
    bool thawed = false;
    if (freeze_tick(&crusher->frozen, &thawed)) {
        return;                                         /* in the ice: nothing moves */
    }
    if (thawed) {
        crusher->events |= CRUSHER_EVENT_THAWED;
    }
    Body *body = &crusher->body;
    crusher->timer += TICK_DT;
    if (crusher->state == CRUSHER_FLUNG) {
        body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
        body->pos.x += body->vel.x * TICK_DT;
        body->pos.y += body->vel.y * TICK_DT;
        crusher->active = crusher->timer < CRUSHER_FLING_TIME;
    } else if (crusher->state == CRUSHER_CROUCHING) {
        body->vel.x = 0.0f;
        if (crusher->timer >= CRUSHER_CROUCH_TIME) {
            hop(crusher, map, target_x);
        }
    } else {
        body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
        const Contacts contacts = physics_move(map, body, TICK_DT);
        if (contacts.left || contacts.right) {
            body->vel.x = 0.0f;
        }
        if (contacts.bottom) {                          /* its point comes down: the street shakes each way */
            crusher->state = CRUSHER_CROUCHING;
            crusher->timer = 0.0f;
            body->vel.x = 0.0f;
            crusher->events |= CRUSHER_EVENT_LAND;
            add_shock(crushers, centre_x(crusher) - 1.0f, feet_y(crusher), -1);
            add_shock(crushers, centre_x(crusher) + 1.0f, feet_y(crusher), 1);
        }
    }
}

static void run_shock(Shockwave *shock, const TileMap *map)
{
    const float step = CRUSHER_SHOCK_SPEED * TICK_DT;
    shock->x += (float)shock->dir * step;
    shock->travelled += step;
    const int col = (int)floorf((shock->x + (float)shock->dir * CRUSHER_SHOCK_WIDTH / 2.0f) / (float)TILE_SIZE);
    const int row = (int)floorf((shock->y - 2.0f) / (float)TILE_SIZE);
    shock->active = shock->travelled < CRUSHER_SHOCK_RANGE_PX && !tilemap_is_solid(map, col, row);
}

void crushers_update(CrusherField *crushers, const TileMap *map, float target_x)
{
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        if (crushers->items[i].active) {
            update_one(crushers, &crushers->items[i], map, target_x);
        }
    }
    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        if (crushers->shocks[i].active) {
            run_shock(&crushers->shocks[i], map);
        }
    }
}

static bool can_be_hit(const Crusher *crusher, Rect area)
{
    return crusher->active && crusher->state != CRUSHER_FLUNG && crusher->flash <= 0.0f && rect_overlaps(crusher_rect(crusher), area);
}

int crushers_hit(CrusherField *crushers, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        Crusher *crusher = &crushers->items[i];
        if (!can_be_hit(crusher, area)) {
            continue;
        }
        crusher->hp--;
        crusher->frozen = 0.0f;
        crusher->flash = CRUSHER_HIT_FLASH;
        if (crusher->hp <= 0) {
            crusher->state = CRUSHER_FLUNG;
            crusher->timer = 0.0f;
            crusher->facing = dir < 0 ? -1 : 1;
            crusher->body.vel = (Vec2){ (float)crusher->facing * CRUSHER_FLING_SPEED_X, CRUSHER_FLING_SPEED_Y };
            crusher->events |= CRUSHER_EVENT_BROKEN;
        } else {
            crusher->events |= CRUSHER_EVENT_HIT;
        }
        count++;
    }
    return count;
}

int crushers_freeze(CrusherField *crushers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        Crusher *crusher = &crushers->items[i];
        if (crusher->active && crusher->state != CRUSHER_FLUNG && rect_overlaps(crusher_rect(crusher), area) && freeze_start(&crusher->frozen)) {
            crusher->events |= CRUSHER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int crushers_touching(const CrusherField *crushers, Rect body)
{
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        const Crusher *crusher = &crushers->items[i];
        if (crusher->active && crusher->state != CRUSHER_FLUNG && crusher->frozen <= 0.0f && rect_overlaps(crusher_rect(crusher), body)) {
            return i;
        }
    }
    return -1;
}

int crushers_shock_touching(const CrusherField *crushers, Rect body)
{
    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        const Shockwave *shock = &crushers->shocks[i];
        const Rect area = { shock->x - CRUSHER_SHOCK_WIDTH / 2.0f, shock->y - CRUSHER_SHOCK_HEIGHT, CRUSHER_SHOCK_WIDTH, CRUSHER_SHOCK_HEIGHT };
        if (shock->active && rect_overlaps(area, body)) {
            return i;
        }
    }
    return -1;
}

int crushers_count(const CrusherField *crushers)
{
    int count = 0;
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        count += crushers->items[i].active ? 1 : 0;
    }
    return count;
}

int crushers_shocks_running(const CrusherField *crushers)
{
    int count = 0;
    for (int i = 0; i < MAX_SHOCKWAVES; i++) {
        count += crushers->shocks[i].active ? 1 : 0;
    }
    return count;
}

CrusherPose crusher_pose(const Crusher *crusher)
{
    CrusherPose pose = { 0.0f, clampf(crusher->flash / CRUSHER_HIT_FLASH, 0.0f, 1.0f), freeze_amount(crusher->frozen), crusher->facing };
    if (crusher->state == CRUSHER_CROUCHING) {
        pose.stretch = -clampf(crusher->timer / CRUSHER_CROUCH_TIME, 0.0f, 1.0f);       /* it sinks onto its point... */
    } else {
        pose.stretch = 1.0f;                                                              /* ...and springs up, stretched in the air (or in flight, broken) */
    }
    return pose;
}
