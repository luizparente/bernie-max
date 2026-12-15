/*
 * swordsman.[ch] - The Bone Swordsmen of Blizzard Pass (see swordsman.h).
 */
#include "npc/swordsman.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"
#include "npc/skeleton_fall.h"

#define SWORDSMAN_STREAM 0x5D0AD5A1u
#define TAU_F 6.2831853f
#define SIGHT_UP_PX 48.0f
#define PULSE_RATE 14.0f        /* rad/s of the outline's pulse */

void swordsmen_clear(SwordsmanField *swordsmen)
{
    memset(swordsmen, 0, sizeof *swordsmen);
}

bool swordsmen_add(SwordsmanField *swordsmen, Vec2 feet, Facing facing)
{
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        Swordsman *swordsman = &swordsmen->items[i];
        if (swordsman->active) {
            continue;
        }
        memset(swordsman, 0, sizeof *swordsman);
        swordsman->active = true;
        swordsman->state = SWORDSMAN_ADVANCING;
        swordsman->facing = (int)facing;
        swordsman->body.size = (Vec2){ SWORDSMAN_WIDTH, SWORDSMAN_HEIGHT };
        swordsman->body.pos = (Vec2){ feet.x - SWORDSMAN_WIDTH / 2.0f, feet.y - SWORDSMAN_HEIGHT };
        swordsman->home_x = feet.x;
        swordsman->next_step = WANDERER_STEP_PX;
        return true;
    }
    return false;
}

Rect swordsman_rect(const Swordsman *swordsman)
{
    return body_rect(&swordsman->body);
}

Rect swordsman_blade_rect(const Swordsman *swordsman)
{
    if (swordsman->state != SWORDSMAN_LUNGE) {
        return (Rect){ 0.0f, 0.0f, 0.0f, 0.0f };
    }
    const Rect body = swordsman_rect(swordsman);
    const float x = swordsman->facing > 0 ? body.x + body.w : body.x - SWORDSMAN_BLADE_REACH_PX;
    return (Rect){ x, body.y + 9.0f, SWORDSMAN_BLADE_REACH_PX, 7.0f };
}

int swordsmen_place(SwordsmanField *swordsmen, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    swordsmen_clear(swordsmen);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SWORDSMAN_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, SWORDSMAN_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_SWORDSMEN) {
        int row;
        if (!bone_walk_spot(map, col, SWORDSMAN_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 75) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (swordsmen_add(swordsmen, feet, facing)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, SWORDSMAN_GAP_MIN_COLS, SWORDSMAN_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Swordsman *swordsman)
{
    return swordsman->body.pos.y + swordsman->body.size.y;
}

static float centre_x(const Swordsman *swordsman)
{
    return swordsman->body.pos.x + swordsman->body.size.x / 2.0f;
}

static bool floor_ahead(const TileMap *map, const Swordsman *swordsman)
{
    const Body *body = &swordsman->body;
    const float x = swordsman->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(swordsman) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void set_state(Swordsman *swordsman, SwordsmanState state)
{
    swordsman->state = state;
    swordsman->timer = 0.0f;
}

/* Moves it along at `speed` (signed, px/s) with the wind's share added, under gravity; turns at a wall. */
static void move(Swordsman *swordsman, const TileMap *map, float speed, float accel)
{
    Body *body = &swordsman->body;
    body->vel.x = approachf(body->vel.x, speed + swordsman->push * SKELETON_WIND_SHARE, accel * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        swordsman->facing = contacts.left ? 1 : -1;
    }
}

static void advance(Swordsman *swordsman, const TileMap *map, Vec2 target_feet)
{
    const float dx = target_feet.x - centre_x(swordsman);
    const bool sees = fabsf(dx) <= SWORDSMAN_NOTICE_PX && fabsf(target_feet.y - feet_y(swordsman)) <= SIGHT_UP_PX;
    if (sees) {
        swordsman->facing = dx < 0.0f ? -1 : 1;
        if (fabsf(dx) <= SWORDSMAN_STRIKE_RANGE_PX) {
            set_state(swordsman, SWORDSMAN_TELEGRAPH);
            swordsman->events |= SWORDSMAN_EVENT_RAISE;
            return;
        }
    } else if ((centre_x(swordsman) - swordsman->home_x) * (float)swordsman->facing > WANDERER_PATROL_PX) {
        swordsman->facing = -swordsman->facing;
    }
    if (!floor_ahead(map, swordsman)) {
        swordsman->facing = -swordsman->facing;
    }
    move(swordsman, map, (float)swordsman->facing * SWORDSMAN_SPEED, SWORDSMAN_ACCEL);
    swordsman->walk_distance += fabsf(swordsman->body.vel.x) * TICK_DT;
    if (swordsman->walk_distance >= swordsman->next_step) {
        swordsman->next_step += WANDERER_STEP_PX;
        swordsman->events |= SWORDSMAN_EVENT_STEP;
    }
}

static void update_one(Swordsman *swordsman, const TileMap *map, Vec2 target_feet, float push)
{
    swordsman->events = 0;
    swordsman->push = push;
    bool thawed = false;
    if (freeze_tick(&swordsman->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        swordsman->events |= SWORDSMAN_EVENT_THAWED;
    }
    if (swordsman->state != SWORDSMAN_ADVANCING) {
        swordsman->timer += TICK_DT;
    }
    switch (swordsman->state) {
    case SWORDSMAN_ADVANCING:
        advance(swordsman, map, target_feet);
        break;
    case SWORDSMAN_TELEGRAPH:
        move(swordsman, map, 0.0f, SWORDSMAN_ACCEL * 3.0f);
        if (swordsman->timer >= SWORDSMAN_TELEGRAPH_TIME) {
            set_state(swordsman, SWORDSMAN_LUNGE);
            swordsman->events |= SWORDSMAN_EVENT_LUNGE;
        }
        break;
    case SWORDSMAN_LUNGE:
        swordsman->body.vel.x = (float)swordsman->facing * SWORDSMAN_LUNGE_SPEED;
        move(swordsman, map, (float)swordsman->facing * SWORDSMAN_LUNGE_SPEED, 100000.0f);
        if (swordsman->timer >= SWORDSMAN_LUNGE_TIME) {
            set_state(swordsman, SWORDSMAN_RECOVER);
        }
        break;
    case SWORDSMAN_RECOVER:
        move(swordsman, map, 0.0f, SWORDSMAN_ACCEL);
        if (swordsman->timer >= SWORDSMAN_RECOVER_TIME) {
            set_state(swordsman, SWORDSMAN_ADVANCING);
        }
        break;
    case SWORDSMAN_COLLAPSED:
        move(swordsman, map, 0.0f, SWORDSMAN_ACCEL * 3.0f);
        if (skeleton_fall_assembling_begins(swordsman->timer)) {
            swordsman->events |= SWORDSMAN_EVENT_REASSEMBLE;                          /* it begins to put itself together */
        }
        if (skeleton_fall_done(swordsman->timer)) {
            swordsman->facing = target_feet.x < centre_x(swordsman) ? -1 : 1;
            set_state(swordsman, SWORDSMAN_ADVANCING);
        }
        break;
    }
}

void swordsmen_update(SwordsmanField *swordsmen, const TileMap *map, Vec2 target_feet, const Wind *wind)
{
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        Swordsman *swordsman = &swordsmen->items[i];
        if (swordsman->active) {
            const float push = wind != NULL ? wind_push_at(wind, centre_x(swordsman)) : 0.0f;
            update_one(swordsman, map, target_feet, push);
        }
    }
}

static bool can_be_hit(const Swordsman *swordsman, Rect area)
{
    return swordsman->active && swordsman->state != SWORDSMAN_COLLAPSED && rect_overlaps(swordsman_rect(swordsman), area);
}

int swordsmen_strike(SwordsmanField *swordsmen, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        Swordsman *swordsman = &swordsmen->items[i];
        if (!can_be_hit(swordsman, area)) {
            continue;
        }
        set_state(swordsman, SWORDSMAN_COLLAPSED);
        swordsman->frozen = 0.0f;
        swordsman->facing = dir < 0 ? -1 : 1;
        swordsman->body.vel.x = (float)swordsman->facing * 20.0f;                      /* the blow's last push: a few px, no more */
        swordsman->events |= SWORDSMAN_EVENT_STRUCK;
        count++;
    }
    return count;
}

int swordsmen_freeze(SwordsmanField *swordsmen, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        Swordsman *swordsman = &swordsmen->items[i];
        if (can_be_hit(swordsman, area) && freeze_start(&swordsman->frozen)) {
            swordsman->events |= SWORDSMAN_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int swordsmen_touching(const SwordsmanField *swordsmen, Rect body)
{
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        const Swordsman *swordsman = &swordsmen->items[i];
        if (swordsman->active && swordsman->state != SWORDSMAN_COLLAPSED && swordsman->frozen <= 0.0f &&
            (rect_overlaps(swordsman_rect(swordsman), body) || rect_overlaps(swordsman_blade_rect(swordsman), body))) {
            return i;
        }
    }
    return -1;
}

int swordsmen_count(const SwordsmanField *swordsmen)
{
    int count = 0;
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        count += swordsmen->items[i].active ? 1 : 0;
    }
    return count;
}

SwordsmanPose swordsman_pose(const Swordsman *swordsman)
{
    SwordsmanPose pose = { 0.0f, 0.0f, 0.0f, clampf(swordsman->push / (WIND_BASE_PX + WIND_GUST_PX), -1.0f, 1.0f), 0.0f,
                           freeze_amount(swordsman->frozen), swordsman->facing, 0.0f };
    switch (swordsman->state) {
    case SWORDSMAN_TELEGRAPH:
        pose.raise = clampf(swordsman->timer / (SWORDSMAN_TELEGRAPH_TIME * 0.4f), 0.0f, 1.0f);
        pose.pulse = 0.5f + 0.5f * sinf(swordsman->timer * PULSE_RATE);
        break;
    case SWORDSMAN_LUNGE:
        pose.raise = 1.0f;
        pose.thrust = clampf(swordsman->timer / SWORDSMAN_LUNGE_TIME, 0.0f, 1.0f);
        break;
    case SWORDSMAN_RECOVER:
        pose.raise = 1.0f - clampf(swordsman->timer / SWORDSMAN_RECOVER_TIME, 0.0f, 1.0f);
        break;
    case SWORDSMAN_COLLAPSED:
        pose.fall = swordsman->timer + TICK_DT;
        break;
    case SWORDSMAN_ADVANCING:
        if (swordsman->frozen <= 0.0f) {
            pose.lean = sinf(swordsman->walk_distance * TAU_F / (2.0f * WANDERER_STEP_PX));
        }
        break;
    }
    return pose;
}
